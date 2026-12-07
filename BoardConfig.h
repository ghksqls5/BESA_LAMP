#pragma once

#include <Arduino.h>

namespace Config {

// Network
constexpr uint16_t WSS_SERVER_PORT = 5000;

// Device identity / mDNS
// One compiled-in certificate covers besa-lamp1 .. besa-lamp<DEVICE_NAME_MAX_INDEX>,
// so the fleet server trusts a single .crt for every BESA board.
// Keep DEVICE_NAME_MAX_INDEX in sync with tools/generate_wss_certificate.py --count.
constexpr char DEVICE_NAME_PREFIX[] = "besa-lamp";
constexpr uint16_t DEVICE_NAME_MAX_INDEX = 64;
// The mDNS service type stays "vesalamp": the RCS lamp server discovers boards
// as _vesalamp._tcp. It is never shown to users.
constexpr char MDNS_SERVICE[] = "vesalamp";
constexpr char MDNS_PROTOCOL[] = "tcp";

// Waveshare ESP32-S3-Relay-1CH
// One relay on GPIO47, active HIGH (Waveshare demo WS_GPIO.h: GPIO_PIN_CH1 47,
// WS_Relay.cpp: Relay_Open() writes HIGH).
// Other onboard pins, unused here: RS485 TX 17 / RX 18 / EN 21, RTC I2C SCL 38 / SDA 39.
constexpr uint8_t RELAY_CHANNEL_COUNT = 1;
constexpr int RELAY_PINS[RELAY_CHANNEL_COUNT] = {47};
constexpr bool RELAY_ACTIVE_HIGH = true;

}  // namespace Config
