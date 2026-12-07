#include "WssHost.h"

#include <esp_http_server.h>
#include <esp_https_server.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <cstring>
#include <new>

#include "CommandHandler.h"
#include "WssCertificate.h"

namespace WssHost {
namespace {

constexpr char WEBSOCKET_PATH[] = "/ws";
constexpr size_t MAX_COMMAND_LENGTH = 255;
constexpr size_t MAX_REPLY_LENGTH = 511;
constexpr UBaseType_t COMMAND_QUEUE_LENGTH = 8;

struct CommandMessage {
  char text[MAX_COMMAND_LENGTH + 1];
};

struct PendingFrame {
  httpd_ws_frame_t frame;
  uint8_t payload[MAX_REPLY_LENGTH + 1];
};

httpd_handle_t server = nullptr;
QueueHandle_t commandQueue = nullptr;
uint32_t lastStartAttempt = 0;
bool startAttempted = false;

esp_err_t rootHandler(httpd_req_t *request) {
  httpd_resp_set_type(request, "text/plain");
  return httpd_resp_sendstr(request, "BESA lamp S3 WSS host\nWebSocket endpoint: /ws\n");
}

esp_err_t websocketHandler(httpd_req_t *request) {
  if (request->method == HTTP_GET) {
    Serial.println("WSS CLIENT CONNECTED fd=" + String(httpd_req_to_sockfd(request)));
    return ESP_OK;
  }

  httpd_ws_frame_t frame = {};
  esp_err_t result = httpd_ws_recv_frame(request, &frame, 0);
  if (result != ESP_OK) return result;
  if (frame.type != HTTPD_WS_TYPE_TEXT) return ESP_OK;
  if (frame.fragmented || !frame.final || frame.len == 0 || frame.len > MAX_COMMAND_LENGTH) {
    Serial.println("ERROR WSS command must be one text frame of 1..255 bytes");
    return ESP_OK;
  }

  CommandMessage message = {};
  frame.payload = reinterpret_cast<uint8_t *>(message.text);
  result = httpd_ws_recv_frame(request, &frame, MAX_COMMAND_LENGTH);
  if (result != ESP_OK) return result;
  message.text[frame.len] = '\0';
  if (!commandQueue || xQueueSend(commandQueue, &message, 0) != pdTRUE) {
    Serial.println("ERROR WSS command queue full");
  }
  return ESP_OK;
}

void sendComplete(esp_err_t result, int socket, void *argument) {
  if (result != ESP_OK) Serial.println("ERROR WSS send failed fd=" + String(socket));
  delete static_cast<PendingFrame *>(argument);
}

void sendToClient(int socket, const String &message) {
  PendingFrame *pending = new (std::nothrow) PendingFrame{};
  if (!pending) return;
  size_t length = message.length();
  if (length > MAX_REPLY_LENGTH) length = MAX_REPLY_LENGTH;
  memcpy(pending->payload, message.c_str(), length);
  pending->payload[length] = '\0';
  pending->frame.final = true;
  pending->frame.fragmented = false;
  pending->frame.type = HTTPD_WS_TYPE_TEXT;
  pending->frame.payload = pending->payload;
  pending->frame.len = length;
  if (httpd_ws_send_data_async(server, socket, &pending->frame, sendComplete, pending) != ESP_OK) delete pending;
}

}  // namespace

bool begin(uint16_t port) {
  if (server) return true;
  uint32_t now = millis();
  if (startAttempted && now - lastStartAttempt < 5000) return false;
  startAttempted = true;
  lastStartAttempt = now;
  if (!port) return false;
  if (!WssCertificate::available()) {
    Serial.println("ERROR WSS certificate is empty. Run tools/generate_wss_certificate.py and rebuild.");
    return false;
  }
  if (!commandQueue) commandQueue = xQueueCreate(COMMAND_QUEUE_LENGTH, sizeof(CommandMessage));
  if (!commandQueue) {
    Serial.println("ERROR WSS command queue allocation failed");
    return false;
  }

  httpd_ssl_config_t config = HTTPD_SSL_CONFIG_DEFAULT();
  config.port_secure = port;
  config.httpd.max_open_sockets = 3;
  config.httpd.lru_purge_enable = true;
  // ESP-IDF expects the PEM length to include the terminating NUL byte.
  config.servercert = reinterpret_cast<const uint8_t *>(WssCertificate::SERVER_CERT);
  config.servercert_len = sizeof(WssCertificate::SERVER_CERT);
  config.prvtkey_pem = reinterpret_cast<const uint8_t *>(WssCertificate::SERVER_KEY);
  config.prvtkey_len = sizeof(WssCertificate::SERVER_KEY);

  esp_err_t result = httpd_ssl_start(&server, &config);
  if (result != ESP_OK) {
    server = nullptr;
    Serial.println("ERROR WSS host start failed: " + String(esp_err_to_name(result)));
    return false;
  }

  httpd_uri_t root = {};
  root.uri = "/";
  root.method = HTTP_GET;
  root.handler = rootHandler;
  if (httpd_register_uri_handler(server, &root) != ESP_OK) {
    stop();
    return false;
  }

  httpd_uri_t websocket = {};
  websocket.uri = WEBSOCKET_PATH;
  websocket.method = HTTP_GET;
  websocket.handler = websocketHandler;
  websocket.is_websocket = true;
  websocket.handle_ws_control_frames = false;
  if (httpd_register_uri_handler(server, &websocket) != ESP_OK) {
    stop();
    return false;
  }

  Serial.println("WSS HOST LISTENING port=" + String(port) + " path=" + WEBSOCKET_PATH);
  return true;
}

void stop() {
  if (server) {
    httpd_ssl_stop(server);
    server = nullptr;
  }
  if (commandQueue) xQueueReset(commandQueue);
  startAttempted = false;
}

void poll() {
  if (!commandQueue) return;
  CommandMessage message;
  while (xQueueReceive(commandQueue, &message, 0) == pdTRUE) CommandHandler::handle(String(message.text));
}

void sendText(const String &message) {
  if (!server) return;
  int clientSockets[3];
  size_t clientCount = 3;
  if (httpd_get_client_list(server, &clientCount, clientSockets) != ESP_OK) return;
  for (size_t index = 0; index < clientCount; ++index) {
    if (httpd_ws_get_fd_info(server, clientSockets[index]) == HTTPD_WS_CLIENT_WEBSOCKET) sendToClient(clientSockets[index], message);
  }
}

bool connected() {
  if (!server) return false;
  int clientSockets[3];
  size_t clientCount = 3;
  if (httpd_get_client_list(server, &clientCount, clientSockets) != ESP_OK) return false;
  for (size_t index = 0; index < clientCount; ++index) {
    if (httpd_ws_get_fd_info(server, clientSockets[index]) == HTTPD_WS_CLIENT_WEBSOCKET) return true;
  }
  return false;
}

bool running() {
  return server != nullptr;
}

}  // namespace WssHost
