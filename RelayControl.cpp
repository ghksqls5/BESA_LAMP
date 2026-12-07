#include "RelayControl.h"

#include "AppSupport.h"
#include "BoardConfig.h"

namespace RelayControl {
namespace {
uint8_t relayState = 0;

void applyState(uint8_t value) {
  for (uint8_t index = 0; index < Config::RELAY_CHANNEL_COUNT; ++index) {
    bool on = value & (1U << index);
    digitalWrite(Config::RELAY_PINS[index], on == Config::RELAY_ACTIVE_HIGH ? HIGH : LOW);
  }
}
}  // namespace

void begin() {
  for (uint8_t index = 0; index < Config::RELAY_CHANNEL_COUNT; ++index) {
    pinMode(Config::RELAY_PINS[index], OUTPUT);
  }
  relayState = 0;
  applyState(relayState);
  AppSupport::reply(String(Config::RELAY_CHANNEL_COUNT) + "CH relay initialized OFF");
}

uint8_t channelMask() {
  return uint8_t((1U << Config::RELAY_CHANNEL_COUNT) - 1U);
}

bool writeState(uint8_t value) {
  value &= channelMask();
  applyState(value);
  relayState = value;
  return true;
}

bool set(uint8_t channel, int action) {
  if (channel < 1 || channel > Config::RELAY_CHANNEL_COUNT) return false;
  const uint8_t mask = uint8_t(1U << (channel - 1));
  uint8_t next = relayState;
  if (action == 0)
    next &= ~mask;
  else if (action == 1)
    next |= mask;
  else if (action == 2)
    next ^= mask;
  else
    return false;
  if (!writeState(next)) return false;
  AppSupport::reply("RELAY " + String(channel) + ((relayState & mask) ? " ON" : " OFF"));
  return true;
}

uint8_t state() {
  return relayState;
}

}  // namespace RelayControl
