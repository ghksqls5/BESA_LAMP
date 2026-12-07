#include "CommandHandler.h"

#include "AppSupport.h"
#include "BoardConfig.h"
#include "NvsStorage.h"
#include "RelayControl.h"
#include "VesaNetwork.h"

namespace CommandHandler {
namespace {
String serialLine;
bool serialInputContext = false;

String relayUsage() {
  return "ERROR usage: RELAY <1.." + String(Config::RELAY_CHANNEL_COUNT) + "|ALL> <ON|OFF|TOGGLE>";
}

String nameUsage() {
  return "ERROR usage: NAME " + String(Config::DEVICE_NAME_PREFIX) + "<1.." + String(Config::DEVICE_NAME_MAX_INDEX) + ">";
}

bool parsePort(String text, uint16_t &port) {
  text.trim();
  if (!text.length()) return false;
  char *end = nullptr;
  unsigned long value = strtoul(text.c_str(), &end, 10);
  if (*end != '\0' || value == 0 || value > 65535) return false;
  port = uint16_t(value);
  return true;
}

// Only names covered by the certificate SAN list are accepted, otherwise the
// board would advertise a name that no client can verify over TLS.
bool isValidDeviceName(const String &name) {
  const String prefix = Config::DEVICE_NAME_PREFIX;
  if (!name.startsWith(prefix) || name.length() <= prefix.length()) return false;
  const String suffix = name.substring(prefix.length());
  for (size_t i = 0; i < suffix.length(); ++i) {
    if (suffix[i] < '0' || suffix[i] > '9') return false;
  }
  if (suffix.length() > 3 || suffix[0] == '0') return false;
  const long index = suffix.toInt();
  return index >= 1 && index <= Config::DEVICE_NAME_MAX_INDEX;
}

// Strips a leading "#<digits> " tag and hands it to AppSupport so every reply
// produced while handling this command carries the same tag back.
String extractReplyTag(String &command) {
  if (!command.startsWith("#")) return "";
  const int separator = command.indexOf(' ');
  if (separator < 2) return "";
  const String tag = command.substring(1, separator);
  if (tag.length() > 10) return "";
  for (size_t i = 0; i < tag.length(); ++i) {
    if (tag[i] < '0' || tag[i] > '9') return "";
  }
  command = command.substring(separator + 1);
  command.trim();
  return tag;
}

void handleRelayCommand(String args) {
  args.trim();
  int separator = args.indexOf(' ');
  if (separator < 0) {
    AppSupport::reply(relayUsage());
    return;
  }
  String channelText = args.substring(0, separator);
  String actionText = args.substring(separator + 1);
  channelText.toUpperCase();
  actionText.trim();
  actionText.toUpperCase();

  // RELAY MASK <hex> sets every channel at once. A fleet controller uses this
  // to restore a board to its intended state in one command after a reboot,
  // instead of sequencing one command per channel.
  if (channelText == "MASK") {
    char *end = nullptr;
    unsigned long value = strtoul(actionText.c_str(), &end, 16);
    if (*end != '\0' || !actionText.length() || value > RelayControl::channelMask()) {
      AppSupport::reply("ERROR usage: RELAY MASK <00.." + String(RelayControl::channelMask(), HEX) + "> (hex)");
      return;
    }
    if (RelayControl::writeState(uint8_t(value))) AppSupport::reply("RELAY MASK state=0x" + String(RelayControl::state(), HEX));
    return;
  }

  int action = actionText == "OFF" ? 0 : actionText == "ON" ? 1 : actionText == "TOGGLE" ? 2 : -1;

  if (channelText == "ALL" && action != -1) {
    const uint8_t mask = RelayControl::channelMask();
    uint8_t next = action == 0 ? 0x00 : action == 1 ? mask : uint8_t(~RelayControl::state() & mask);
    if (RelayControl::writeState(next)) AppSupport::reply("RELAY ALL state=0x" + String(RelayControl::state(), HEX));
  } else if (!RelayControl::set(uint8_t(channelText.toInt()), action)) {
    AppSupport::reply(relayUsage());
  }
}

void handleNameCommand(String args) {
  args.trim();
  if (!args.length()) {
    const String &stored = NvsStorage::deviceName();
    AppSupport::reply("NAME " + (stored.length() ? stored : String("<unset>")) + " mdns=" + VesaNetwork::mdnsHostname() + ".local");
    return;
  }
  if (!isValidDeviceName(args)) {
    AppSupport::reply(nameUsage());
    return;
  }
  if (!NvsStorage::saveDeviceName(args)) {
    AppSupport::reply("ERROR NAME NVS save failed");
    return;
  }
  AppSupport::reply("NAME " + args + " saved, mdns=" + args + ".local");
  VesaNetwork::restartMdns();
}

void handleWifiSetCommand(String args) {
  args.trim();
  const int separator = args.indexOf(' ');
  const String ssid = separator < 0 ? args : args.substring(0, separator);
  const String password = separator < 0 ? String("") : args.substring(separator + 1);
  if (!ssid.length()) {
    AppSupport::reply("ERROR usage: WIFI SET <ssid> <password>");
    return;
  }
  // The reply is sent before the radio drops so a fleet controller sees the
  // command was accepted; the connection then closes for up to ~40 seconds.
  AppSupport::reply("WIFI SET applying ssid=" + ssid + ", the link drops now");
  const bool ok = VesaNetwork::applyWifiCredentials(ssid, password);
  AppSupport::reply(ok ? "WIFI SET OK ip=" + VesaNetwork::wifiStatus() : "ERROR WIFI SET failed, previous AP restored");
}
}  // namespace

void pollSerial() {
  while (Serial.available()) {
    char c = char(Serial.read());
    if (c == '\r') continue;
    if (c == '\n') {
      serialInputContext = true;
      handle(serialLine);
      serialInputContext = false;
      serialLine = "";
    } else if (c >= 32 && c <= 126 && serialLine.length() < 255) {
      serialLine += c;
    }
  }
}

void handle(String command) {
  command.trim();
  if (!command.length()) return;
  AppSupport::setReplyTag(extractReplyTag(command));
  if (!command.length()) {
    AppSupport::setReplyTag("");
    return;
  }

  String upper = command;
  upper.toUpperCase();

  if (upper.startsWith("RELAY ")) {
    handleRelayCommand(command.substring(6));
  } else if (upper == "NAME") {
    handleNameCommand("");
  } else if (upper.startsWith("NAME ")) {
    handleNameCommand(command.substring(5));
  } else if (upper == "WIFI SETUP") {
    if (!serialInputContext) {
      AppSupport::reply("ERROR WIFI SETUP is available only over USB Serial. Use WIFI SET <ssid> <password> remotely.");
    } else {
      AppSupport::reply("WIFI SETUP starting in STA mode");
      AppSupport::reply(VesaNetwork::configureFromSerial() ? "WIFI SETUP OK" : "ERROR WIFI SETUP failed");
    }
  } else if (upper.startsWith("WIFI SET ")) {
    handleWifiSetCommand(command.substring(9));
  } else if (upper == "WIFI STATUS") {
    AppSupport::reply("WIFI STATUS ip=" + VesaNetwork::wifiStatus() + " mode=" +
                      String(NvsStorage::wifiIp().length() ? "STATIC" : "DHCP") + " ssid=" + NvsStorage::wifiSsid());
  } else if (upper == "WSS PORT") {
    AppSupport::reply("WSS PORT " + String(VesaNetwork::wssServerPort()));
  } else if (upper.startsWith("WSS PORT ")) {
    uint16_t port = 0;
    if (!parsePort(command.substring(9), port)) {
      AppSupport::reply("ERROR usage: WSS PORT <1..65535>");
    } else if (VesaNetwork::setWssServerPort(port)) {
      AppSupport::reply("WSS PORT " + String(port) + " saved");
    } else {
      AppSupport::reply("ERROR WSS port NVS save failed");
    }
  } else if (upper == "STATUS") {
    String status = "STATUS name=" + (NvsStorage::deviceName().length() ? NvsStorage::deviceName() : String("<unset>"));
    status += " mdns=" + VesaNetwork::mdnsHostname() + ".local";
    status += " wifi=" + VesaNetwork::wifiStatus();
    status += " ssid=" + NvsStorage::wifiSsid();
    status += " wss=" + String(VesaNetwork::connected() ? "up" : "down");
    status += " wss_port=" + String(VesaNetwork::wssServerPort());
    status += " relays=0x" + String(RelayControl::state(), HEX);
    AppSupport::reply(status);
  } else if (upper == "HELP") {
    AppSupport::reply("Commands: RELAY <1.." + String(Config::RELAY_CHANNEL_COUNT) +
                      "|ALL> <ON|OFF|TOGGLE>, RELAY MASK <hex>, NAME [name], WIFI <SETUP|STATUS>, WIFI SET <ssid> <password>, "
                      "WSS PORT [1..65535], STATUS, HELP. "
                      "Prefix any command with #<n> to get the same tag on its replies.");
  } else {
    AppSupport::reply("ERROR unknown command: " + command);
  }

  AppSupport::setReplyTag("");
}

}  // namespace CommandHandler
