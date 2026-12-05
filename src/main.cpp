#include "BuzzerController.h"
#include "ClockDisplayHAL.h"
#include "EspWebServer.h"
#include "GifPlayer.h"
#include "NetworkManager.h"
#include "SerialHelper.h"
#include "UsbWebController.h"
#include "WordClock.h"
#include "config.h"
#include <Arduino.h>

NetworkManager networkManager(DEFAULT_WIFI_SSID, DEFAULT_WIFI_PASSWORD,
                              MDNS_HOSTNAME);
ClockDisplayHAL clockDisplayHAL(LED_PIN, 80);
GifPlayer gifPlayer(&clockDisplayHAL);
BuzzerController buzzerController(BUZZER_PIN);
WordClock wordClock(&clockDisplayHAL, &networkManager, &gifPlayer,
                    &buzzerController);
UsbWebController usbController(&networkManager, &wordClock, &gifPlayer);
EspWebServer espWebServer(&networkManager, &wordClock, &gifPlayer,
                          &usbController);

unsigned long lastClockTick = 0;

void setup() {
  initSerial();
  clockDisplayHAL.setup();
  networkManager.setup();
  wordClock.setup();
  usbController.setup();
  espWebServer.setup();
}

void loop() {
  usbController.update();
  espWebServer.update();
  networkManager.update();

  unsigned long now = millis();
  if (now - lastClockTick >= 1000) {
    lastClockTick = now;
    wordClock.displayTime();
  }
  wordClock.updateAnimation();

  delay(5);
}
