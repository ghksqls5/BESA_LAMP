#pragma once

#include <Arduino.h>

namespace CommandHandler {

void pollSerial();
void handle(String command);

}  // namespace CommandHandler
