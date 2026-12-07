#include "VesaNetwork.h"

#include <ESPmDNS.h>
#include <WiFi.h>

#include "AppSupport.h"
#include "BoardConfig.h"
#include "NvsStorage.h"
#include "WssHost.h"

namespace VesaNetwork {
namespace {
uint32_t lastWifiAttempt = 0;
bool restartWssHost = false;
bool mdnsRunning = false;

void startMdns() {
  if (mdnsRunning) return;
  const String host = mdnsHostname();
  const bool provisioned = NvsStorage::deviceName().length() > 0;
  MDNS.end();
  if (!MDNS.begin(host.c_str())) {
    Serial.println("ERROR mDNS responder start failed");
    return;
  }
  const uint16_t port = NvsStorage::wssServerPort();
  MDNS.addService(Config::MDNS_SERVICE, Config::MDNS_PROTOCOL, port);
  MDNS.addServiceTxt(Config::MDNS_SERVICE, Config::MDNS_PROTOCOL, "name", host);
  MDNS.addServiceTxt(Config::MDNS_SERVICE, Config::MDNS_PROTOCOL, "path", "/ws");
  MDNS.addServiceTxt(Config::MDNS_SERVICE, Config::MDNS_PROTOCOL, "provisioned", provisioned ? "1" : "0");
  mdnsRunning = true;
  Serial.println("mDNS: " + host + ".local service=_" + Config::MDNS_SERVICE + "._" + Config::MDNS_PROTOCOL + " port=" + String(port));
  if (!provisioned) {
    Serial.println("WARNING device name is not set. Run: NAME " + String(Config::DEVICE_NAME_PREFIX) + "1");
    Serial.println("WARNING the WSS certificate does not cover this fallback name, so TLS hostname checks will fail.");
  }
}

void stopMdns() {
  if (!mdnsRunning) return;
  MDNS.end();
  mdnsRunning = false;
}

bool readSerialLine(String &line, uint32_t timeoutMs) {
  line = "";
  uint32_t started = millis();
  while (!timeoutMs || millis() - started < timeoutMs) {
    while (Serial.available()) {
      char c = char(Serial.read());
      if (c == '\r') {
        if (Serial.peek() == '\n') Serial.read();
        return true;
      }
      if (c == '\n') return true;
      if (uint8_t(c) >= 32 && line.length() < 127) line += c;
    }
    delay(10);
  }
  return false;
}

bool parseSelection(const String &text, int count, int &selection) {
  if (!text.length()) return false;
  char *end = nullptr;
  long value = strtol(text.c_str(), &end, 10);
  if (*end != '\0' || value < 1 || value > count) return false;
  selection = int(value - 1);
  return true;
}

bool isYes(String answer) {
  answer.trim();
  answer.toUpperCase();
  return answer == "Y" || answer == "YES" || answer == "1";
}

bool isUsableStaticIp(const IPAddress &ip, const IPAddress &gateway, const IPAddress &subnet) {
  bool hostIsNetwork = true;
  bool hostIsBroadcast = true;
  for (uint8_t index = 0; index < 4; ++index) {
    if ((ip[index] & subnet[index]) != (gateway[index] & subnet[index])) return false;
    uint8_t host = ip[index] & uint8_t(~subnet[index]);
    if (host != 0) hostIsNetwork = false;
    if (host != uint8_t(~subnet[index])) hostIsBroadcast = false;
  }
  return ip != gateway && !hostIsNetwork && !hostIsBroadcast;
}

bool runWifiSetup() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // 2026-11-30: Wi-Fi 절전 끔 — 명령 응답 지연(수백ms~2초) 방지
  while (true) {
    WiFi.disconnect(false, false);
    Serial.println("Wi-Fi AP scanning...");
    int count = WiFi.scanNetworks(false, true);
    if (count <= 0) {
      Serial.println("No Wi-Fi AP found. Press Enter to scan again.");
      String ignored;
      readSerialLine(ignored, 0);
      WiFi.scanDelete();
      continue;
    }

    int selected = -1;
    for (int index = 0; index < count; ++index) {
      Serial.println(String(index + 1) + ") " + WiFi.SSID(index) + " RSSI=" + String(WiFi.RSSI(index)) + "dBm");
    }
    while (selected < 0) {
      Serial.print("Select AP number: ");
      String input;
      readSerialLine(input, 0);
      input.trim();
      if (!parseSelection(input, count, selected)) Serial.println("Invalid AP number.");
    }

    String selectedSsid = WiFi.SSID(selected);
    WiFi.scanDelete();
    Serial.print("Password (press Enter for open AP): ");
    String selectedPassword;
    readSerialLine(selectedPassword, 0);

    IPAddress none(0, 0, 0, 0);
    WiFi.config(none, none, none);
    Serial.print("Connecting with DHCP");
    WiFi.begin(selectedSsid.c_str(), selectedPassword.c_str());
    uint8_t result = WiFi.waitForConnectResult(20000);
    Serial.println();
    if (result != WL_CONNECTED) {
      Serial.println("Wi-Fi connection or DHCP failed. Check the password and select the AP again.");
      continue;
    }

    IPAddress dhcpIp = WiFi.localIP();
    IPAddress dhcpGateway = WiFi.gatewayIP();
    IPAddress dhcpSubnet = WiFi.subnetMask();
    IPAddress dhcpDns = WiFi.dnsIP(0);
    Serial.println("DHCP IP      : " + dhcpIp.toString());
    Serial.println("DHCP gateway : " + dhcpGateway.toString());
    Serial.println("DHCP subnet  : " + dhcpSubnet.toString());
    Serial.println("DHCP DNS     : " + dhcpDns.toString());

    Serial.print("Use a static IP? [y/N]: ");
    String answer;
    readSerialLine(answer, 0);
    String selectedIp;
    String selectedGateway;
    String selectedSubnet;
    if (isYes(answer)) {
      while (true) {
        Serial.print("Static IP: ");
        readSerialLine(selectedIp, 0);
        selectedIp.trim();
        IPAddress parsedIp;
        if (!parsedIp.fromString(selectedIp)) {
          Serial.println("Invalid IPv4 address. Enter it again.");
          continue;
        }
        if (!isUsableStaticIp(parsedIp, dhcpGateway, dhcpSubnet)) {
          Serial.println("사용할 수 없는 IP: DHCP gateway와 network 부분이 다르거나 host 주소가 아닙니다. 다시 입력하세요.");
          continue;
        }
        selectedIp = parsedIp.toString();
        selectedGateway = dhcpGateway.toString();
        selectedSubnet = dhcpSubnet.toString();
        break;
      }
    }

    if (NvsStorage::saveWifi(selectedSsid, selectedPassword, selectedIp, selectedGateway, selectedSubnet)) {
      Serial.println("Wi-Fi settings saved to NVS: ssid=" + selectedSsid + " ip=" + (selectedIp.length() ? selectedIp : "DHCP"));
      WiFi.disconnect(false, false);
      return true;
    } else {
      Serial.println("ERROR Wi-Fi settings could not be saved to NVS");
      WiFi.disconnect(false, false);
      return false;
    }
  }
}

void applyIpConfiguration() {
  if (!NvsStorage::wifiIp().length()) return;
  IPAddress localIp;
  if (!localIp.fromString(NvsStorage::wifiIp())) return;
  IPAddress gateway;
  IPAddress subnet;
  if (!gateway.fromString(NvsStorage::wifiGateway())) gateway = IPAddress(localIp[0], localIp[1], localIp[2], 1);
  if (!subnet.fromString(NvsStorage::wifiSubnet())) subnet = IPAddress(255, 255, 255, 0);
  IPAddress secondaryDns(8, 8, 8, 8);
  if (!WiFi.config(localIp, gateway, subnet, gateway, secondaryDns)) Serial.println("ERROR Wi-Fi static IP configuration failed");
}

bool connectStoredWifi(uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // 2026-11-30: Wi-Fi 절전 끔 — 명령 응답 지연 방지
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
  applyIpConfiguration();
  Serial.print("Connecting to stored AP: " + NvsStorage::wifiSsid());
  WiFi.begin(NvsStorage::wifiSsid().c_str(), NvsStorage::wifiPassword().c_str());
  uint8_t result = WiFi.waitForConnectResult(timeoutMs);
  Serial.println();
  if (result != WL_CONNECTED) return false;
  Serial.println("Wi-Fi connected: ip=" + WiFi.localIP().toString() + " gateway=" + WiFi.gatewayIP().toString());
  return true;
}
}  // namespace

String mdnsHostname() {
  const String &stored = NvsStorage::deviceName();
  if (stored.length()) return stored;
  uint8_t mac[6] = {0};
  WiFi.macAddress(mac);
  char buffer[32];
  snprintf(buffer, sizeof(buffer), "%s-%02x%02x%02x", Config::DEVICE_NAME_PREFIX, mac[3], mac[4], mac[5]);
  return String(buffer);
}

void restartMdns() {
  stopMdns();
  if (WiFi.status() == WL_CONNECTED) startMdns();
}

void configureAtBoot() {
  if (NvsStorage::wifiConfigured()) {
    Serial.println("Stored Wi-Fi: ssid=" + NvsStorage::wifiSsid() + " ip=" + (NvsStorage::wifiIp().length() ? NvsStorage::wifiIp() : "DHCP"));
    if (!connectStoredWifi(8000)) Serial.println("Stored AP connection failed. Use WIFI SETUP over USB Serial to change settings.");
  } else {
    Serial.println("No Wi-Fi settings in NVS. Use WIFI SETUP over USB Serial.");
  }
}

bool configureFromSerial() {
  WssHost::stop();
  WiFi.disconnect(false, false);
  if (!runWifiSetup()) return false;
  if (!connectStoredWifi(20000)) {
    Serial.println("Saved Wi-Fi settings, but connection failed.");
    return false;
  }
  startMdns();
  WssHost::begin(NvsStorage::wssServerPort());
  Serial.println("Wi-Fi settings saved to flash and applied.");
  return true;
}

bool applyWifiCredentials(const String &ssid, const String &password) {
  if (!ssid.length()) return false;

  const String previousSsid = NvsStorage::wifiSsid();
  const String previousPassword = NvsStorage::wifiPassword();
  const bool hadPrevious = NvsStorage::wifiConfigured();

  stopMdns();
  WssHost::stop();
  WiFi.disconnect(false, false);

  // A new site means a new subnet, so any stored static IP is meaningless here.
  // Provisioning always lands on DHCP; use WIFI SETUP over serial to pin an IP.
  IPAddress none(0, 0, 0, 0);
  WiFi.config(none, none, none);
  WiFi.begin(ssid.c_str(), password.c_str());
  if (WiFi.waitForConnectResult(20000) == WL_CONNECTED) {
    if (NvsStorage::saveWifi(ssid, password, "", "", "")) {
      Serial.println("WIFI SET connected and saved: ssid=" + ssid + " ip=" + WiFi.localIP().toString());
      startMdns();
      WssHost::begin(NvsStorage::wssServerPort());
      return true;
    }
    Serial.println("ERROR WIFI SET connected but the NVS write failed");
  } else {
    Serial.println("ERROR WIFI SET could not connect to " + ssid);
  }

  if (!hadPrevious) {
    lastWifiAttempt = millis();
    return false;
  }
  Serial.println("WIFI SET rolling back to " + previousSsid);
  WiFi.disconnect(false, false);
  applyIpConfiguration();
  WiFi.begin(previousSsid.c_str(), previousPassword.c_str());
  if (WiFi.waitForConnectResult(20000) == WL_CONNECTED) {
    Serial.println("WIFI SET rollback connected: ip=" + WiFi.localIP().toString());
    startMdns();
    WssHost::begin(NvsStorage::wssServerPort());
  } else {
    Serial.println("ERROR WIFI SET rollback failed. The retry loop keeps trying.");
  }
  lastWifiAttempt = millis();
  return false;
}

void begin() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // 2026-11-30: Wi-Fi 절전 끔 — 명령 응답 지연 방지
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
  if (NvsStorage::wifiConfigured()) {
    lastWifiAttempt = millis();
    if (WiFi.status() == WL_CONNECTED) {
      AppSupport::reply("Wi-Fi connected: " + WiFi.localIP().toString());
      startMdns();
      WssHost::begin(NvsStorage::wssServerPort());
    } else {
      applyIpConfiguration();
      WiFi.begin(NvsStorage::wifiSsid().c_str(), NvsStorage::wifiPassword().c_str());
      AppSupport::reply("Wi-Fi connecting: " + NvsStorage::wifiSsid());
    }
  } else {
    AppSupport::reply("Wi-Fi disabled: settings are not configured");
  }
}

void poll() {
  uint32_t now = millis();
  if (WiFi.status() != WL_CONNECTED) {
    stopMdns();
    WssHost::stop();
    if (NvsStorage::wifiConfigured() && now - lastWifiAttempt >= 10000) {
      lastWifiAttempt = now;
      WiFi.disconnect();
      applyIpConfiguration();
      WiFi.begin(NvsStorage::wifiSsid().c_str(), NvsStorage::wifiPassword().c_str());
      Serial.println("Wi-Fi connecting...");
    }
    return;
  }
  startMdns();
  if (!WssHost::running()) WssHost::begin(NvsStorage::wssServerPort());
  WssHost::poll();
  if (restartWssHost) {
    restartWssHost = false;
    WssHost::stop();
    WssHost::begin(NvsStorage::wssServerPort());
    // The advertised port is part of the service record, so re-announce it.
    stopMdns();
    startMdns();
  }
}

void sendLine(const String &message) {
  WssHost::sendText(message);
}

bool connected() {
  return WssHost::connected();
}

String wifiStatus() {
  return WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "down";
}

uint16_t wssServerPort() {
  return NvsStorage::wssServerPort();
}

bool setWssServerPort(uint16_t port) {
  if (!port || !NvsStorage::saveWssServerPort(port)) return false;
  restartWssHost = true;
  return true;
}

}  // namespace VesaNetwork
