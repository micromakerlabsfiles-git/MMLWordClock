#include "EspWebServer.h"
#include "SerialHelper.h"
#include "WebPageHtml.h"

EspWebServer::EspWebServer(NetworkManager *networkManager, WordClock *wordClock,
                           GifPlayer *gifPlayer, UsbWebController *usbController)
    : networkManager(networkManager), wordClock(wordClock),
      gifPlayer(gifPlayer), usbController(usbController), server(80),
      started(false), otaStarted(false), otaError(""), httpGifBuf(nullptr),
      httpGifLen(0), httpGifOverflow(false) {}

void EspWebServer::registerRoutes() {
  server.on("/", HTTP_GET, [this]() {
    networkManager->notifyWebActivity();
    server.send_P(200, "text/html", WEB_PAGE_HTML);
  });

  server.on("/api/status", HTTP_GET, [this]() {
    networkManager->notifyWebActivity();
    server.send(200, "application/json", usbController->buildStatusJson());
  });

  server.on("/api/command", HTTP_POST, [this]() {
    networkManager->notifyWebActivity();
    if (!server.hasArg("plain")) {
      server.send(400, "application/json", "{\"error\":\"Missing body\"}");
      return;
    }
    String body = server.arg("plain");
    usbController->executeCommandLine(body);
    server.send(200, "application/json", usbController->buildStatusJson());
  });

  server.on(
      "/api/gif", HTTP_POST,
      [this]() {
        networkManager->notifyWebActivity();
        bool ok = false;
        String errMsg = "Invalid GIF or exceeds 32KB";
        if (httpGifOverflow) {
          errMsg = "GIF exceeds 32KB limit or out of heap";
        } else if (httpGifBuf == nullptr || httpGifLen == 0) {
          errMsg = "No GIF data received";
        } else {
          ok = gifPlayer->saveAndLoadGIF(httpGifBuf, httpGifLen);
          if (!ok) {
            errMsg = "GIF decode/save failed (" + String(httpGifLen) +
                     " bytes, err=" + String(gifPlayer->getLastError()) +
                     ", freeHeap=" + String(ESP.getFreeHeap()) + ")";
          }
        }
        if (httpGifBuf != nullptr) {
          free(httpGifBuf);
          httpGifBuf = nullptr;
        }
        httpGifLen = 0;
        httpGifOverflow = false;

        if (ok) {
          wordClock->playGifNow();
          server.send(200, "application/json",
                      usbController->buildStatusJson());
        } else {
          server.send(400, "application/json",
                      "{\"error\":\"" + errMsg + "\"}");
        }
      },
      [this]() {
        networkManager->notifyWebActivity();
        HTTPUpload &upload = server.upload();
        if (upload.status == UPLOAD_FILE_START) {
          if (httpGifBuf != nullptr) {
            free(httpGifBuf);
            httpGifBuf = nullptr;
          }
          httpGifLen = 0;
          httpGifOverflow = false;
          httpGifBuf = nullptr;
        } else if (upload.status == UPLOAD_FILE_WRITE) {
          if (!httpGifOverflow && upload.currentSize > 0) {
            size_t needed = httpGifLen + upload.currentSize;
            if (needed <= GifPlayer::MAX_GIF_BYTES) {
              uint8_t *grown = (uint8_t *)realloc(httpGifBuf, needed);
              if (grown == nullptr) {
                httpGifOverflow = true;
              } else {
                httpGifBuf = grown;
                memcpy(httpGifBuf + httpGifLen, upload.buf, upload.currentSize);
                httpGifLen = needed;
              }
            } else {
              httpGifOverflow = true;
            }
          }
        } else if (upload.status == UPLOAD_FILE_END) {
          // Handled in completion callback
        } else if (upload.status == UPLOAD_FILE_ABORTED) {
          if (httpGifBuf != nullptr) {
            free(httpGifBuf);
            httpGifBuf = nullptr;
          }
          httpGifLen = 0;
          httpGifOverflow = true;
        }
      });

  server.on(
      "/api/ota", HTTP_POST,
      [this]() {
        networkManager->notifyWebActivity();
        bool ok = (otaError.length() == 0 && !Update.hasError());
        server.sendHeader("Connection", "close");
        if (ok) {
          server.send(
              200, "application/json",
              "{\"ok\":true,\"message\":\"Firmware updated! Rebooting...\"}");
          delay(400);
          ESP.restart();
        } else {
          String msg =
              otaError.length() > 0 ? otaError : String(Update.errorString());
          msg.replace("\"", "'");
          server.send(400, "application/json",
                      "{\"ok\":false,\"error\":\"" + msg + "\"}");
        }
      },
      [this]() {
        networkManager->notifyWebActivity();
        HTTPUpload &upload = server.upload();
        if (upload.status == UPLOAD_FILE_START) {
          otaError = "";
          if (wordClock) {
            wordClock->stopGif();
          }
          SERIAL_PRINT("Web OTA start: ");
          SERIAL_PRINTLN(upload.filename);
          if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
            otaError = Update.errorString();
            SERIAL_PRINT("OTA begin failed: ");
            SERIAL_PRINTLN(otaError);
          }
        } else if (upload.status == UPLOAD_FILE_WRITE) {
          if (otaError.length() == 0 && upload.currentSize > 0) {
            if (Update.write(upload.buf, upload.currentSize) !=
                upload.currentSize) {
              otaError = Update.errorString();
            }
          }
        } else if (upload.status == UPLOAD_FILE_END) {
          if (otaError.length() == 0) {
            if (Update.end(true)) {
              SERIAL_PRINT("Web OTA success, bytes: ");
              SERIAL_PRINTLN(upload.totalSize);
            } else {
              otaError = Update.errorString();
            }
          }
        } else if (upload.status == UPLOAD_FILE_ABORTED) {
          Update.abort();
          otaError = "OTA upload aborted";
        }
      });

  server.onNotFound([this]() {
    networkManager->notifyWebActivity();
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
  });
}

void EspWebServer::startOtaService() {
  if (otaStarted) {
    return;
  }
  ArduinoOTA.setMdnsEnabled(false);
  ArduinoOTA.setPort(3232);
  ArduinoOTA.setHostname(networkManager->getMdnsHostname().c_str());
  ArduinoOTA.onStart([this]() {
    networkManager->notifyWebActivity();
    if (wordClock) {
      wordClock->clearDisplay();
    }
    SERIAL_PRINTLN("ArduinoOTA update starting...");
  });
  ArduinoOTA.onEnd([]() { SERIAL_PRINTLN("ArduinoOTA complete; rebooting."); });
  ArduinoOTA.onError([](ota_error_t error) {
    SERIAL_PRINT("ArduinoOTA error: ");
    SERIAL_PRINTLN((int)error);
  });
  ArduinoOTA.begin();
  otaStarted = true;
  SERIAL_PRINTLN("ArduinoOTA listening on port 3232.");
}

void EspWebServer::setup() {
  registerRoutes();
  if (networkManager->isWebReady()) {
    server.begin();
    started = true;
    SERIAL_PRINTLN("HTTP WebServer started on port 80.");
    startOtaService();
  }
}

void EspWebServer::update() {
  if (networkManager->isWebReady()) {
    if (!started) {
      server.begin();
      started = true;
      SERIAL_PRINTLN("HTTP WebServer started on port 80.");
    }
    if (!otaStarted) {
      startOtaService();
    }
    server.handleClient();
    ArduinoOTA.handle();
  } else {
    if (started) {
      server.stop();
      started = false;
    }
    if (otaStarted) {
      ArduinoOTA.end();
      otaStarted = false;
    }
  }
}
