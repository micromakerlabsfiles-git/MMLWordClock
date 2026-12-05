#ifndef ESP_WEB_SERVER_H
#define ESP_WEB_SERVER_H

#include "GifPlayer.h"
#include "NetworkManager.h"
#include "UsbWebController.h"
#include "WordClock.h"
#include <Arduino.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <WebServer.h>

class EspWebServer {
public:
  EspWebServer(NetworkManager *networkManager, WordClock *wordClock,
               GifPlayer *gifPlayer, UsbWebController *usbController);
  void setup();
  void update();

private:
  NetworkManager *networkManager;
  WordClock *wordClock;
  GifPlayer *gifPlayer;
  UsbWebController *usbController;
  WebServer server;
  bool started;
  bool otaStarted;
  String otaError;

  uint8_t *httpGifBuf;
  size_t httpGifLen;
  bool httpGifOverflow;

  void registerRoutes();
  void startOtaService();
};

#endif
