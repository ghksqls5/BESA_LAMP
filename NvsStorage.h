#pragma once

#include <Arduino.h>

namespace NvsStorage {

bool begin();
bool ready();
bool wifiConfigured();
const String &wifiSsid();
const String &wifiPassword();
const String &wifiIp();
const String &wifiGateway();
const String &wifiSubnet();
uint16_t wssServerPort();
// Empty until the board is provisioned with the NAME command.
const String &deviceName();
bool saveWifi(const String &ssid, const String &password, const String &ip, const String &gateway, const String &subnet);
bool saveWssServerPort(uint16_t port);
bool saveDeviceName(const String &name);

}  // namespace NvsStorage
