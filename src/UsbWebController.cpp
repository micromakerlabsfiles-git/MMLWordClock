#include "UsbWebController.h"

UsbWebController::UsbWebController(NetworkManager *networkManager,
                                   WordClock *wordClock, GifPlayer *gifPlayer)
    : networkManager(networkManager), wordClock(wordClock),
      gifPlayer(gifPlayer), inputBuffer(""), lastStatusPush(0) {}

void UsbWebController::setup() {
  inputBuffer.reserve(512);
  if (Serial) {
    sendStatus();
  }
}

void UsbWebController::update() {
  while (Serial.available() > 0) {
    usbHostActive = true;
    char c = (char)Serial.read();
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      inputBuffer.trim();
      if (inputBuffer.length() > 0) {
        executeCommandLine(inputBuffer, true);
      }
      inputBuffer = "";
    } else if (inputBuffer.length() < 512) {
      inputBuffer += c;
    }
  }

  unsigned long now = millis();
  if ((Serial || usbHostActive) && (now - lastStatusPush >= statusInterval)) {
    sendStatus();
  }
}

void UsbWebController::cancelGifUpload() {
  if (gifUploadBuf != nullptr) {
    free(gifUploadBuf);
    gifUploadBuf = nullptr;
  }
  gifUploadExpected = 0;
  gifUploadOffset = 0;
}

static int b64Val(char c) {
  if (c >= 'A' && c <= 'Z')
    return c - 'A';
  if (c >= 'a' && c <= 'z')
    return c - 'a' + 26;
  if (c >= '0' && c <= '9')
    return c - '0' + 52;
  if (c == '+')
    return 62;
  if (c == '/')
    return 63;
  return -1;
}

size_t UsbWebController::decodeBase64(const String &b64, uint8_t *out,
                                        size_t maxOut) {
  size_t outLen = 0;
  int val = 0;
  int valb = -8;
  for (unsigned int i = 0; i < b64.length(); i++) {
    char c = b64[i];
    if (c == '=')
      break;
    int d = b64Val(c);
    if (d == -1)
      continue;
    val = (val << 6) + d;
    valb += 6;
    if (valb >= 0) {
      if (outLen >= maxOut)
        return outLen;
      out[outLen++] = (uint8_t)((val >> valb) & 0xFF);
      valb -= 8;
    }
  }
  return outLen;
}

void UsbWebController::executeCommandLine(const String &line, bool fromUsb) {
  if (!line.startsWith("{")) {
    if (fromUsb && line.equalsIgnoreCase("STATUS")) {
      sendStatus();
    }
    return;
  }

  String cmd;
  if (!extractString(line, "cmd", cmd)) {
    return;
  }

  if (cmd == "status") {
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_wifi") {
    String ssid, password;
    if (extractString(line, "ssid", ssid)) {
      extractString(line, "password", password);
      networkManager->setWiFiCredentials(ssid, password);
      wordClock->displayTime(true);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "remove_wifi") {
    String ssid;
    if (extractString(line, "ssid", ssid)) {
      networkManager->removeWiFiCredentials(ssid);
      wordClock->displayTime(true);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "clear_wifi") {
    networkManager->clearWiFiCredentials();
    wordClock->displayTime(true);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_default_wifi") {
    String ssid, password;
    extractString(line, "ssid", ssid);
    extractString(line, "password", password);
    networkManager->setDefaultWiFi(ssid, password);
    wordClock->displayTime(true);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_mdns") {
    String host;
    if (extractString(line, "host", host)) {
      networkManager->setMdnsHostname(host);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "reconnect_wifi") {
    networkManager->reconnectNow(fromUsb ? 0 : 150);
    wordClock->displayTime(true);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_power") {
    bool enabled = true;
    if (extractBool(line, "enabled", enabled)) {
      wordClock->setDisplayEnabled(enabled);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "set_brightness") {
    long brightness = 80;
    if (extractLong(line, "brightness", brightness)) {
      if (brightness < 0)
        brightness = 0;
      if (brightness > 255)
        brightness = 255;
      wordClock->setBrightness((uint8_t)brightness);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "set_color") {
    String mode = "";
    bool solid = false;
    String colorStr = "#FFFFFF";
    if (!extractString(line, "mode", mode)) {
      if (extractBool(line, "solid", solid)) {
        mode = solid ? "solid" : "random";
      } else {
        mode = wordClock->getColorMode();
      }
    }
    extractString(line, "color", colorStr);
    if (colorStr.startsWith("#")) {
      colorStr = colorStr.substring(1);
    }
    uint32_t colorVal = (uint32_t)strtoul(colorStr.c_str(), nullptr, 16);
    wordClock->setColorSettings(mode, colorVal);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_timezone") {
    bool autoTz = true;
    long offset = 0;
    extractBool(line, "auto", autoTz);
    extractLong(line, "offset", offset);
    networkManager->setTimezoneMode(autoTz, offset);
    wordClock->displayTime(true);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_wifi_timers") {
    long connectTimeoutMs = (long)networkManager->getWifiConnectTimeoutMs();
    long sleepDelayMs = (long)networkManager->getWifiSleepDelayMs();
    extractLong(line, "connectTimeoutMs", connectTimeoutMs);
    extractLong(line, "sleepDelayMs", sleepDelayMs);
    if (connectTimeoutMs < 0)
      connectTimeoutMs = 0;
    if (sleepDelayMs < 0)
      sleepDelayMs = 0;
    networkManager->setWifiPowerTimers((unsigned long)connectTimeoutMs,
                                       (unsigned long)sleepDelayMs);
    wordClock->displayTime(true);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "sync_time") {
    networkManager->syncNow();
    wordClock->displayTime(true);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_time") {
    long long epochSec = 0;
    long offsetSec = 0;
    bool hasOffset = extractLong(line, "offset", offsetSec);
    if (extractLongLong(line, "epoch", epochSec)) {
      networkManager->setManualEpochTime(epochSec, hasOffset, offsetSec);
      wordClock->displayTime(true);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "set_chime") {
    String mode = "pulse_count";
    if (extractString(line, "mode", mode)) {
      wordClock->setChimeMode(mode);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "test_chime") {
    wordClock->testHourlyChime();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "set_buzzer") {
    bool enabled = wordClock->isBuzzerEnabled();
    bool activeType = wordClock->isBuzzerActiveType();
    extractBool(line, "enabled", enabled);
    extractBool(line, "activeType", activeType);
    wordClock->setBuzzerSettings(enabled, activeType);
    if (fromUsb)
      sendStatus();
  } else if (cmd == "test_buzzer") {
    wordClock->testBuzzer();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "add_alarm") {
    long h = 7, m = 0, days = 0;
    bool en = true;
    extractLong(line, "hour", h);
    extractLong(line, "minute", m);
    extractLong(line, "daysMask", days);
    extractBool(line, "enabled", en);
    if (h >= 0 && h <= 23 && m >= 0 && m <= 59 && days >= 0 && days <= 127) {
      wordClock->addAlarm((uint8_t)h, (uint8_t)m, (uint8_t)days, en);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "toggle_alarm") {
    long idx = -1;
    bool en = true;
    if (extractLong(line, "index", idx) && extractBool(line, "enabled", en)) {
      wordClock->setAlarmEnabled((int)idx, en);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "delete_alarm") {
    long idx = -1;
    if (extractLong(line, "index", idx)) {
      wordClock->removeAlarm((int)idx);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "stop_alarm") {
    wordClock->stopAlarm();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "test_alarm") {
    wordClock->testAlarm();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "gif_begin" && fromUsb) {
    cancelGifUpload();
    long size = 0;
    if (extractLong(line, "size", size) && size > 0 &&
        (size_t)size <= GifPlayer::MAX_GIF_BYTES) {
      gifUploadBuf = (uint8_t *)malloc((size_t)size);
      if (gifUploadBuf != nullptr) {
        gifUploadExpected = (size_t)size;
        gifUploadOffset = 0;
        Serial.println("@JSON:{\"type\":\"gif_ack\",\"ok\":true,\"offset\":0}");
        return;
      }
    }
    Serial.println("@JSON:{\"type\":\"gif_ack\",\"ok\":false,\"message\":\"Invalid GIF size or out of memory\"}");
  } else if (cmd == "gif_chunk" && fromUsb) {
    String b64;
    if (gifUploadBuf != nullptr && extractString(line, "data", b64)) {
      size_t decoded = decodeBase64(b64, gifUploadBuf + gifUploadOffset,
                                    gifUploadExpected - gifUploadOffset);
      gifUploadOffset += decoded;
      Serial.print("@JSON:{\"type\":\"gif_ack\",\"ok\":true,\"offset\":");
      Serial.print(gifUploadOffset);
      Serial.println("}");
    } else {
      Serial.println("@JSON:{\"type\":\"gif_ack\",\"ok\":false,\"message\":\"No active GIF upload\"}");
    }
  } else if (cmd == "gif_end" && fromUsb) {
    bool autoPlay = true;
    extractBool(line, "autoPlay", autoPlay);
    bool ok = false;
    String errMsg = "";
    if (gifUploadBuf == nullptr || gifUploadExpected == 0) {
      errMsg = "No active GIF upload buffer";
    } else if (gifUploadOffset != gifUploadExpected) {
      errMsg = "Size mismatch: got " + String(gifUploadOffset) + " of " +
               String(gifUploadExpected) + " bytes";
    } else {
      ok = gifPlayer->saveAndLoadGIF(gifUploadBuf, gifUploadExpected);
      if (!ok) {
        errMsg = "ESP32 failed to decode/allocate GIF (" +
                 String(gifUploadExpected) + " bytes, err=" +
                 String(gifPlayer->getLastError()) + ", freeHeap=" +
                 String(ESP.getFreeHeap()) + ")";
      }
    }
    cancelGifUpload();
    if (ok && autoPlay) {
      wordClock->playGifNow();
    }
    Serial.print("@JSON:{\"type\":\"gif_done\",\"ok\":");
    Serial.print(ok ? "true" : "false");
    if (!ok && errMsg.length() > 0) {
      Serial.print(",\"message\":\"");
      Serial.print(escapeJson(errMsg));
      Serial.print("\"");
    }
    Serial.println("}");
    sendStatus();
  } else if (cmd == "clear_gif") {
    cancelGifUpload();
    wordClock->clearCustomGif();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "play_gif") {
    wordClock->playGifNow();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "stop_gif") {
    wordClock->stopGif();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "test_word") {
    String word;
    if (extractString(line, "word", word)) {
      wordClock->testWord(word);
      if (fromUsb)
        sendStatus();
    }
  } else if (cmd == "test_all") {
    wordClock->testAllLeds();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "clear") {
    wordClock->clearDisplay();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "resume") {
    wordClock->resumeClock();
    if (fromUsb)
      sendStatus();
  } else if (cmd == "reboot") {
    if (fromUsb) {
      Serial.println(
          "@JSON:{\"type\":\"info\",\"message\":\"Rebooting ESP32-C3...\"}");
      Serial.flush();
    }
    delay(150);
    ESP.restart();
  }
}

String UsbWebController::buildStatusJson() {
  char hexColor[8];
  snprintf(hexColor, sizeof(hexColor), "#%06lX",
           (unsigned long)(wordClock->getSolidColor() & 0xFFFFFF));

  String savedArr = "[";
  int count = networkManager->getSavedWifiCount();
  for (int i = 0; i < count; i++) {
    if (i > 0)
      savedArr += ",";
    savedArr += "\"" + escapeJson(networkManager->getSavedWifiSsid(i)) + "\"";
  }
  savedArr += "]";

  String json = "{";
  json += "\"type\":\"status\",";
  json += "\"wifiConnected\":" +
          String(networkManager->isConnected() ? "true" : "false") + ",";
  json += "\"apActive\":" +
          String(networkManager->isApActive() ? "true" : "false") + ",";
  json += "\"apSsid\":\"" + escapeJson(networkManager->getApSsid()) + "\",";
  json += "\"wifiSleeping\":" +
          String(networkManager->isWifiSleeping() ? "true" : "false") + ",";
  json += "\"wifiModemSleep\":" +
          String(networkManager->isModemPowerSave() ? "true" : "false") + ",";
  json += "\"wifiTimedOut\":" +
          String(networkManager->isWifiConnectTimedOut() ? "true" : "false") +
          ",";
  json += "\"usingDefaultWifi\":" +
          String(networkManager->isUsingDefaultWifi() ? "true" : "false") + ",";
  json += "\"wifiConnectTimeoutMs\":" +
          String(networkManager->getWifiConnectTimeoutMs()) + ",";
  json += "\"wifiSleepDelayMs\":" +
          String(networkManager->getWifiSleepDelayMs()) + ",";
  json += "\"ssid\":\"" + escapeJson(networkManager->getSsid()) + "\",";
  json += "\"defaultSsid\":\"" + escapeJson(networkManager->getDefaultSsid()) +
          "\",";
  json += "\"savedWifis\":" + savedArr + ",";
  json += "\"mdnsHost\":\"" + escapeJson(networkManager->getMdnsHostname()) +
          "\",";
  json += "\"ip\":\"" + networkManager->getIpAddress() + "\",";
  json += "\"rssi\":" + String(networkManager->getRssi()) + ",";
  json += "\"timeSynced\":" +
          String(networkManager->isTimeSynced() ? "true" : "false") + ",";
  json += "\"timeStr\":\"" + wordClock->getCurrentTimeString() + "\",";
  json += "\"words\":\"" + escapeJson(wordClock->getCurrentWords()) + "\",";
  json += "\"tzAuto\":" +
          String(networkManager->isTimezoneAuto() ? "true" : "false") + ",";
  json += "\"gmtOffset\":" + String(networkManager->getGmtOffsetSec()) + ",";
  json += "\"enabled\":" +
          String(wordClock->isDisplayEnabled() ? "true" : "false") + ",";
  json += "\"brightness\":" + String(wordClock->getBrightness()) + ",";
  json += "\"colorMode\":\"" + wordClock->getColorMode() + "\",";
  json += "\"chimeMode\":\"" + wordClock->getChimeMode() + "\",";
  json += "\"buzzerEnabled\":" +
          String(wordClock->isBuzzerEnabled() ? "true" : "false") + ",";
  json += "\"buzzerActiveType\":" +
          String(wordClock->isBuzzerActiveType() ? "true" : "false") + ",";
  json += "\"solidColorMode\":" +
          String(wordClock->isSolidColorMode() ? "true" : "false") + ",";
  json += "\"color\":\"" + String(hexColor) + "\",";
  json +=
      "\"gifReady\":" + String(wordClock->isGifReady() ? "true" : "false") + ",";
  json += "\"gifPlaying\":" +
          String(wordClock->isGifPlaying() ? "true" : "false") + ",";
  json += "\"gifSize\":" + String(wordClock->getGifSize()) + ",";
  String alarmsArr = "[";
  int almCount = wordClock->getAlarmCount();
  for (int i = 0; i < almCount; i++) {
    if (i > 0)
      alarmsArr += ",";
    AlarmEntry a = wordClock->getAlarm(i);
    alarmsArr += "{\"enabled\":" + String(a.enabled ? "true" : "false") +
                 ",\"hour\":" + String(a.hour) +
                 ",\"minute\":" + String(a.minute) +
                 ",\"daysMask\":" + String(a.daysMask) + "}";
  }
  alarmsArr += "]";

  json +=
      "\"testMode\":" + String(wordClock->isTestMode() ? "true" : "false") +
      ",";
  json += "\"alarmRinging\":" +
          String(wordClock->isAlarmRinging() ? "true" : "false") + ",";
  json += "\"alarms\":" + alarmsArr;
  json += "}";
  return json;
}

void UsbWebController::sendStatus() {
  lastStatusPush = millis();
  Serial.print("@JSON:");
  Serial.println(buildStatusJson());
}

bool UsbWebController::extractString(const String &json, const char *key,
                                     String &out) {
  String pattern = String("\"") + key + "\"";
  int idx = json.indexOf(pattern);
  if (idx == -1)
    return false;

  idx = json.indexOf(':', idx + pattern.length());
  if (idx == -1)
    return false;

  int len = json.length();
  idx++;
  while (idx < len && (json[idx] == ' ' || json[idx] == '\t'))
    idx++;

  if (idx >= len || json[idx] != '"')
    return false;

  idx++;
  String result = "";
  while (idx < len) {
    char c = json[idx++];
    if (c == '\\' && idx < len) {
      char next = json[idx++];
      result += next;
    } else if (c == '"') {
      out = result;
      return true;
    } else {
      result += c;
    }
  }
  return false;
}

bool UsbWebController::extractLong(const String &json, const char *key,
                                   long &out) {
  long long val = 0;
  if (!extractLongLong(json, key, val))
    return false;
  out = (long)val;
  return true;
}

bool UsbWebController::extractLongLong(const String &json, const char *key,
                                       long long &out) {
  String pattern = String("\"") + key + "\"";
  int idx = json.indexOf(pattern);
  if (idx == -1)
    return false;

  idx = json.indexOf(':', idx + pattern.length());
  if (idx == -1)
    return false;

  const char *ptr = json.c_str() + idx + 1;
  while (*ptr == ' ' || *ptr == '\t')
    ptr++;

  char *endPtr = nullptr;
  long long val = strtoll(ptr, &endPtr, 10);
  if (endPtr == ptr)
    return false;

  out = val;
  return true;
}

bool UsbWebController::extractBool(const String &json, const char *key,
                                   bool &out) {
  String pattern = String("\"") + key + "\"";
  int idx = json.indexOf(pattern);
  if (idx == -1)
    return false;

  idx = json.indexOf(':', idx + pattern.length());
  if (idx == -1)
    return false;

  int len = json.length();
  idx++;
  while (idx < len && (json[idx] == ' ' || json[idx] == '\t'))
    idx++;

  if (json.startsWith("true", idx)) {
    out = true;
    return true;
  }
  if (json.startsWith("false", idx)) {
    out = false;
    return true;
  }
  return false;
}

String UsbWebController::escapeJson(const String &src) {
  String out = "";
  out.reserve(src.length());
  for (unsigned int i = 0; i < src.length(); i++) {
    char c = src[i];
    if (c == '"' || c == '\\') {
      out += '\\';
    }
    if ((uint8_t)c >= 0x20) {
      out += c;
    }
  }
  return out;
}
