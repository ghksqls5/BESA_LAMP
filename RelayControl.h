#pragma once

#include <Arduino.h>

namespace RelayControl {

void begin();
// action: 0 = OFF, 1 = ON, 2 = TOGGLE
bool set(uint8_t channel, int action);
bool writeState(uint8_t value);
uint8_t state();
// Bit mask of the implemented channels, bit 0 = CH1.
uint8_t channelMask();

}  // namespace RelayControl
