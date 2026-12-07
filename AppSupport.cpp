#include "AppSupport.h"

#include "VesaNetwork.h"

namespace AppSupport {
namespace {
String currentTag;
}  // namespace

void setReplyTag(const String &tag) {
  currentTag = tag;
}

const String &replyTag() {
  return currentTag;
}

void reply(const String &message) {
  String line = currentTag.length() ? "#" + currentTag + " " + message : message;
  Serial.println(line);
  VesaNetwork::sendLine(line);
}

uint8_t parseHexBytes(String text, uint8_t *data, uint8_t maxLength) {
  uint8_t count = 0;
  text.trim();
  while (text.length() && count < maxLength) {
    int separator = text.indexOf(' ');
    String token = separator < 0 ? text : text.substring(0, separator);
    text = separator < 0 ? "" : text.substring(separator + 1);
    token.trim();
    if (!token.length()) continue;
    char *end = nullptr;
    unsigned long value = strtoul(token.c_str(), &end, 16);
    if (*end != '\0' || value > 0xFF) return 0;
    data[count++] = uint8_t(value);
  }
  return count;
}

}  // namespace AppSupport
