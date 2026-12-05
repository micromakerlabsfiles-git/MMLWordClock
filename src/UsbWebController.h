#ifndef USB_WEB_CONTROLLER_H
#define USB_WEB_CONTROLLER_H

#include "GifPlayer.h"
#include "NetworkManager.h"
#include "WordClock.h"
#include <Arduino.h>

class UsbWebController {
public:
  UsbWebController(NetworkManager *networkManager, WordClock *wordClock,
                   GifPlayer *gifPlayer);
  void setup();
  void update();
  void sendStatus();
  String buildStatusJson();
  void executeCommandLine(const String &line, bool fromUsb = false);

private:
  NetworkManager *networkManager;
  WordClock *wordClock;
  GifPlayer *gifPlayer;
  String inputBuffer;
  unsigned long lastStatusPush;
  bool usbHostActive = false;
  const unsigned long statusInterval = 2000;

  uint8_t *gifUploadBuf = nullptr;
  size_t gifUploadExpected = 0;
  size_t gifUploadOffset = 0;

  void cancelGifUpload();
  size_t decodeBase64(const String &b64, uint8_t *out, size_t maxOut);
  bool extractString(const String &json, const char *key, String &out);
  bool extractLong(const String &json, const char *key, long &out);
  bool extractLongLong(const String &json, const char *key, long long &out);
  bool extractBool(const String &json, const char *key, bool &out);
  String escapeJson(const String &src);
};

#endif
