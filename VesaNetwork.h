#pragma once

#include <Arduino.h>

namespace VesaNetwork {

void configureAtBoot();
bool configureFromSerial();
// Non-interactive provisioning usable over WSS. Connects with the new
// credentials before storing them and falls back to the previous AP on
// failure, so a wrong password cannot strand the board.
bool applyWifiCredentials(const String &ssid, const String &password);
// mDNS hostname in use; the stored device name, or a MAC-derived fallback
// while the board is unprovisioned.
String mdnsHostname();
void restartMdns();
void begin();
void poll();
void sendLine(const String &message);
bool connected();
String wifiStatus();
uint16_t wssServerPort();
bool setWssServerPort(uint16_t port);

}  // namespace VesaNetwork
