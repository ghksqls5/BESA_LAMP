/*
 * BESA lamp relay controller for Waveshare ESP32-S3-Relay-1CH
 *
 * Arduino IDE:
 *   Board: ESP32S3 Dev Module
 *   USB CDC On Boot: Enabled   (Serial = the USB-C port)
 *   Flash Size: 16MB (128Mb)
 *   Partition Scheme: any scheme with >= 1.3MB app
 *
 * Serial runs over the ESP32-S3 native USB (USB-Serial/JTAG) on the USB-C
 * port. No external adapter or buttons are needed for upload; if an upload
 * fails, hold BOOT, tap RESET, release BOOT and retry.
 *
 * The WSS TLS certificate is compiled in from WssCertificate.h. It covers
 * besa-lamp1 .. besa-lamp64; regenerate it only to change the name limit or
 * validity:
 *   python .\tools\generate_wss_certificate.py --prefix besa-lamp
 *
 * Commands:
 *   RELAY <1|ALL> <ON|OFF|TOGGLE>
 *   RELAY MASK <hex>
 *   NAME [besa-lamp<n>]
 *   WIFI SETUP | WIFI SET <ssid> <password> | WIFI STATUS
 *   WSS PORT | WSS PORT 5000
 *   STATUS | HELP
 */

#include <Arduino.h>

#include "AppSupport.h"
#include "CommandHandler.h"
#include "NvsStorage.h"
#include "RelayControl.h"
#include "VesaNetwork.h"

void setup() {
  Serial.begin(115200);
  // 2026-11-30: USB-C 가 꽂혀 있는데 시리얼을 읽는 쪽이 없으면 println 이 막혀 명령 응답이 2~4초 늦어짐.
  // 전송 대기를 0으로 → 읽는 쪽이 없으면 출력만 버리고 바로 진행.
  Serial.setTxTimeoutMs(0);
  delay(500);
  Serial.println("\nBESA lamp S3 1CH relay controller starting");

  NvsStorage::begin();
  VesaNetwork::configureAtBoot();
  RelayControl::begin();
  VesaNetwork::begin();

  AppSupport::reply("Ready. Type HELP and press Enter.");
}

void loop() {
  CommandHandler::pollSerial();
  VesaNetwork::poll();
  yield();
  delay(1);
}
