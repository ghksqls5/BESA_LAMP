#pragma once

#include <Arduino.h>

namespace WssHost {

// Starts a TLS WebSocket host at wss://<board-ip>:<port>/ws.
// The certificate and private key are compiled into the firmware from
// WssCertificate.h, so no filesystem partition is required.
bool begin(uint16_t port);
void stop();

// Runs queued commands in the Arduino main loop. TLS/WebSocket I/O itself runs
// in the ESP-IDF HTTPS server task.
void poll();
void sendText(const String &message);
bool connected();
bool running();

}  // namespace WssHost      