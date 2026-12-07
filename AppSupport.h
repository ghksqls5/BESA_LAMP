#pragma once

#include <Arduino.h>

namespace AppSupport {

void reply(const String &message);
uint8_t parseHexBytes(String text, uint8_t *data, uint8_t maxLength);

// Replies to a tagged command are prefixed with the same "#<n>" tag so a fleet
// controller can match a response to the command that caused it. Untagged
// output (Wi-Fi events, boot messages) carries no prefix and reads as an
// asynchronous event.
void setReplyTag(const String &tag);
const String &replyTag();

}  // namespace AppSupport
