#include "NvsStorage.h"

#include <Preferences.h>

#include "BoardConfig.h"

namespace NvsStorage {
namespace {
Preferences preferences;
bool storageReady = false;
bool hasWifi = false;
String ssid;
String password;
String ip;
String gateway;
String subnet;
uint16_t serverPort = Config::WSS_SERVER_PORT;
String device;

bool writeSucceeded(size_t result) {
  return result > 0;
}
}  // namespace

bool begin() {
  storageReady = preferences.begin("vesalamp", false);
  if (!storageReady) {
    Serial.println("ERROR NVS open failed");
    return false;
  }

  hasWifi = preferences.getBool("wifi_set", false);
  ssid = preferences.getString("wifi_ssid", "");
  password = preferences.getString("wifi_pw", "");
  ip = preferences.getString("wifi_ip", "");
  gateway = preferences.getString("wifi_gw", "");
  subnet = preferences.getString("wifi_mask", "");
  serverPort = preferences.getUShort("wss_port", Config::WSS_SERVER_PORT);
  device = preferences.getString("dev_name", "");
  if (!ssid.length()) hasWifi = false;
  if (!serverPort) serverPort = Config::WSS_SERVER_PORT;

  Serial.println("NVS loaded: wifi=" + String(hasWifi ? "configured" : "not configured") + " wss_port=" + String(serverPort) +
                 " name=" + (device.length() ? device : "<unset>"));
  return true;
}

bool ready() {
  return storageReady;
}

bool wifiConfigured() {
  return hasWifi;
}

const String &wifiSsid() {
  return ssid;
}

const String &wifiPassword() {
  return password;
}

const String &wifiIp() {
  return ip;
}

const String &wifiGateway() {
  return gateway;
}

const String &wifiSubnet() {
  return subnet;
}

uint16_t wssServerPort() {
  return serverPort;
}

const String &deviceName() {
  return device;
}

bool saveWifi(const String &newSsid, const String &newPassword, const String &newIp, const String &newGateway, const String &newSubnet) {
  if (!storageReady || !newSsid.length()) return false;
  if (!writeSucceeded(preferences.putString("wifi_ssid", newSsid))) return false;
  if (preferences.putString("wifi_pw", newPassword) == 0 && newPassword.length()) return false;
  if (preferences.putString("wifi_ip", newIp) == 0 && newIp.length()) return false;
  if (preferences.putString("wifi_gw", newGateway) == 0 && newGateway.length()) return false;
  if (preferences.putString("wifi_mask", newSubnet) == 0 && newSubnet.length()) return false;
  if (!preferences.putBool("wifi_set", true)) return false;
  ssid = newSsid;
  password = newPassword;
  ip = newIp;
  gateway = newGateway;
  subnet = newSubnet;
  hasWifi = true;
  return true;
}

bool saveWssServerPort(uint16_t port) {
  if (!storageReady || !port) return false;
  if (port == serverPort) return true;
  if (!preferences.putUShort("wss_port", port)) return false;
  serverPort = port;
  return true;
}

bool saveDeviceName(const String &name) {
  if (!storageReady || !name.length()) return false;
  if (name == device) return true;
  if (!writeSucceeded(preferences.putString("dev_name", name))) return false;
  device = name;
  return true;
}

}  // namespace NvsStorage
