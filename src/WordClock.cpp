#include "WordClock.h"
#include "SerialHelper.h"
#include <math.h>

#define NVS_NAMESPACE "worldclock"

const uint32_t COLORS[] = {0xFF0000, 0x00FF00, 0x0000FF, 0xFFFF00,
                           0xFF00FF, 0x00FFFF, 0xFFFFFF, 0xA52A2A};

WordClock::WordClock(ClockDisplayHAL *clockDisplayHAL,
                     NetworkManager *networkManager, GifPlayer *gifPlayer,
                     BuzzerController *buzzerController)
    : lastHour(-1), allLastHighlightedWords(""), currentWordsReadable(""),
      activeWordCount(0), clockDisplayHAL(clockDisplayHAL),
      networkManager(networkManager), gifPlayer(gifPlayer),
      buzzerController(buzzerController), displayEnabled(true),
      colorMode(COLOR_RANDOM), chimeMode(CHIME_PULSE_COUNT),
      solidColor(0xFFFFFF), testMode(false), lastAnimFrameMs(0),
      chimeActive(false), activeChimeEffect(CHIME_PULSE_COUNT), chimeHour(12),
      chimeStartMs(0), chimeDurationMs(0), gifPlaying(false),
      nextGifFrameMs(0), alarmCount(0), alarmActive(false), alarmStartMs(0),
      alarmDurationMs(10000), lastAlarmYday(-1), lastAlarmMinuteOfDay(-1) {
  for (int i = 0; i < MAX_ACTIVE_WORDS; ++i) {
    randomWordColors[i] = 0xFFFFFF;
  }
  for (int i = 0; i < MAX_ALARMS; ++i) {
    alarms[i] = {false, 7, 0, 0};
  }
}

ColorMode WordClock::parseColorMode(const String &mode) {
  if (mode == "solid")
    return COLOR_SOLID;
  if (mode == "aura")
    return COLOR_AURA;
  if (mode == "breathing")
    return COLOR_BREATHING;
  if (mode == "fairy")
    return COLOR_FAIRY;
  if (mode == "aurora")
    return COLOR_AURORA;
  if (mode == "sunset")
    return COLOR_SUNSET;
  if (mode == "cyber")
    return COLOR_CYBER;
  return COLOR_RANDOM;
}

String WordClock::colorModeToString(ColorMode mode) {
  switch (mode) {
  case COLOR_SOLID:
    return "solid";
  case COLOR_AURA:
    return "aura";
  case COLOR_BREATHING:
    return "breathing";
  case COLOR_FAIRY:
    return "fairy";
  case COLOR_AURORA:
    return "aurora";
  case COLOR_SUNSET:
    return "sunset";
  case COLOR_CYBER:
    return "cyber";
  case COLOR_RANDOM:
  default:
    return "random";
  }
}

ChimeMode WordClock::parseChimeMode(const String &mode) {
  if (mode == "ripple")
    return CHIME_RIPPLE;
  if (mode == "sparkle")
    return CHIME_SPARKLE;
  if (mode == "sweep")
    return CHIME_SWEEP;
  if (mode == "off")
    return CHIME_OFF;
  return CHIME_PULSE_COUNT;
}

String WordClock::chimeModeToString(ChimeMode mode) {
  switch (mode) {
  case CHIME_RIPPLE:
    return "ripple";
  case CHIME_SPARKLE:
    return "sparkle";
  case CHIME_SWEEP:
    return "sweep";
  case CHIME_OFF:
    return "off";
  case CHIME_PULSE_COUNT:
  default:
    return "pulse_count";
  }
}

bool WordClock::isAnimatedMode() const {
  return colorMode != COLOR_RANDOM && colorMode != COLOR_SOLID;
}

void WordClock::loadSettings() {
  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, true)) {
    displayEnabled = prefs.getBool("disp_on", true);
    uint8_t savedBrightness = prefs.getUChar("brightness", 80);
    String savedMode = prefs.getString("color_mode", "");
    if (savedMode.length() > 0) {
      colorMode = parseColorMode(savedMode);
    } else {
      bool legacySolid = prefs.getBool("solid_mode", false);
      colorMode = legacySolid ? COLOR_SOLID : COLOR_RANDOM;
    }
    chimeMode = parseChimeMode(prefs.getString("chime_mode", "pulse_count"));
    solidColor = prefs.getUInt("solid_col", 0xFFFFFF);
    bool buzEnabled = prefs.getBool("buz_en", true);
    bool buzActive = prefs.getBool("buz_act", false);

    alarmCount = prefs.getInt("alm_cnt", 0);
    if (alarmCount < 0)
      alarmCount = 0;
    if (alarmCount > MAX_ALARMS)
      alarmCount = MAX_ALARMS;
    for (int i = 0; i < alarmCount; ++i) {
      String key = "alm_" + String(i);
      uint32_t packed = prefs.getUInt(key.c_str(), 0);
      alarms[i].enabled = (packed & 0x01) != 0;
      alarms[i].hour = (uint8_t)((packed >> 8) & 0xFF);
      alarms[i].minute = (uint8_t)((packed >> 16) & 0xFF);
      alarms[i].daysMask = (uint8_t)((packed >> 24) & 0x7F);
      if (alarms[i].hour > 23)
        alarms[i].hour = 0;
      if (alarms[i].minute > 59)
        alarms[i].minute = 0;
    }
    prefs.end();

    clockDisplayHAL->setBrightness(savedBrightness, false);
    if (buzzerController) {
      buzzerController->setEnabled(buzEnabled);
      buzzerController->setActiveType(buzActive);
    }
  }
}

void WordClock::saveAlarms() {
  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putInt("alm_cnt", alarmCount);
    for (int i = 0; i < MAX_ALARMS; ++i) {
      String key = "alm_" + String(i);
      if (i < alarmCount) {
        uint32_t packed = (uint32_t)(alarms[i].enabled ? 1 : 0) |
                          ((uint32_t)alarms[i].hour << 8) |
                          ((uint32_t)alarms[i].minute << 16) |
                          ((uint32_t)(alarms[i].daysMask & 0x7F) << 24);
        prefs.putUInt(key.c_str(), packed);
      } else {
        prefs.remove(key.c_str());
      }
    }
    prefs.end();
  }
}

void WordClock::saveSettings() {
  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putBool("disp_on", displayEnabled);
    prefs.putUChar("brightness", clockDisplayHAL->getBrightness());
    prefs.putString("color_mode", colorModeToString(colorMode));
    prefs.putString("chime_mode", chimeModeToString(chimeMode));
    prefs.putBool("solid_mode", colorMode == COLOR_SOLID);
    prefs.putUInt("solid_col", solidColor);
    if (buzzerController) {
      prefs.putBool("buz_en", buzzerController->isEnabled());
      prefs.putBool("buz_act", buzzerController->isActiveType());
    }
    prefs.end();
  }
}

void WordClock::setup() {
  loadSettings();
  if (buzzerController) {
    buzzerController->setup();
  }
  gifPlayer->setup();
  if (!displayEnabled) {
    clockDisplayHAL->clearPixels(true);
  }
}

String WordClock::getMinutesWord(int minute) {
  if (minute < 5)
    return "OCLOCK";
  else if (minute < 10)
    return "FIVE";
  else if (minute < 15)
    return "TEN";
  else if (minute < 20)
    return "FIFTEEN";
  else if (minute < 25)
    return "TWENTY";
  else if (minute < 30)
    return "TWENTYFIVE";
  else if (minute < 35)
    return "THIRTY";
  else if (minute < 40)
    return "TWENTYFIVE";
  else if (minute < 45)
    return "TWENTY";
  else if (minute < 50)
    return "FIFTEEN";
  else if (minute < 55)
    return "TEN";
  else
    return "FIVE";
}

uint32_t WordClock::getRandomColor() {
  int index = random(0, sizeof(COLORS) / sizeof(COLORS[0]));
  return COLORS[index];
}

uint32_t WordClock::computePixelColor(uint8_t x, uint8_t y, int wordIdx,
                                      unsigned long nowMs) {
  Adafruit_NeoPixel &px = clockDisplayHAL->pixels;

  switch (colorMode) {
  case COLOR_SOLID:
    return solidColor;

  case COLOR_AURA: {
    uint16_t hue = (uint16_t)((nowMs * 10UL) + (uint32_t)x * 3200UL +
                              (uint32_t)y * 2400UL);
    return px.gamma32(px.ColorHSV(hue, 220, 255));
  }

  case COLOR_BREATHING: {
    float phase = ((nowMs % 4000UL) / 4000.0f) * 2.0f * (float)M_PI;
    float factor = 0.12f + 0.88f * (0.5f * (1.0f - cosf(phase)));
    uint8_t r = (uint8_t)(((solidColor >> 16) & 0xFF) * factor);
    uint8_t g = (uint8_t)(((solidColor >> 8) & 0xFF) * factor);
    uint8_t b = (uint8_t)((solidColor & 0xFF) * factor);
    return px.Color(r, g, b);
  }

  case COLOR_FAIRY: {
    float t = nowMs * 0.004f + (x * 1.7f + y * 2.3f);
    float sparkle =
        0.35f + 0.65f * (0.5f + 0.5f * sinf(t) * cosf(t * 0.63f + x));
    uint16_t hue = (uint16_t)(5200 + (int)(1600.0f * sinf(t * 0.5f + y)));
    uint8_t val = (uint8_t)(sparkle * 255.0f);
    return px.gamma32(px.ColorHSV(hue, 185, val));
  }

  case COLOR_AURORA: {
    float wave = 0.5f + 0.5f * sinf(nowMs * 0.0012f + x * 0.45f - y * 0.35f);
    uint16_t hue = (uint16_t)(21000 + wave * 28000.0f);
    uint8_t val =
        (uint8_t)(150 + 105 * (0.5f + 0.5f * cosf(nowMs * 0.0017f + y * 0.6f)));
    return px.gamma32(px.ColorHSV(hue, 235, val));
  }

  case COLOR_SUNSET: {
    float wave = 0.5f + 0.5f * sinf(nowMs * 0.001f + x * 0.35f + y * 0.4f);
    int32_t hueSigned = (int32_t)(-5500 + wave * 15000.0f);
    uint16_t hue = (uint16_t)(hueSigned & 0xFFFF);
    return px.gamma32(px.ColorHSV(hue, 235, 255));
  }

  case COLOR_CYBER: {
    float wave = 0.5f + 0.5f * sinf(nowMs * 0.002f + x * 0.5f + y * 0.3f);
    uint16_t hue = (uint16_t)(32768 + wave * 22000.0f);
    return px.gamma32(px.ColorHSV(hue, 245, 255));
  }

  case COLOR_RANDOM:
  default:
    return randomWordColors[wordIdx];
  }
}

void WordClock::renderActiveWords(bool rerollRandomColors) {
  if (activeWordCount <= 0) {
    return;
  }

  if (rerollRandomColors) {
    for (int i = 0; i < activeWordCount; ++i) {
      randomWordColors[i] = getRandomColor();
    }
  }

  unsigned long nowMs = millis();
  clockDisplayHAL->clearPixels(false);

  for (int i = 0; i < activeWordCount; ++i) {
    uint8_t y = 0, startX = 0, endX = 0;
    if (clockDisplayHAL->getWordBounds(activeWords[i], y, startX, endX)) {
      for (uint8_t x = startX; x <= endX; ++x) {
        clockDisplayHAL->setPixel(x, y, computePixelColor(x, y, i, nowMs));
      }
    }
  }

  clockDisplayHAL->show();
}

void WordClock::startHourlyChime(int hour, bool forcePreview) {
  ChimeMode effect = chimeMode;
  if (effect == CHIME_OFF) {
    if (!forcePreview) {
      return;
    }
    effect = CHIME_PULSE_COUNT;
  }

  if (hour < 1 || hour > 12) {
    hour = 12;
  }

  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }

  activeChimeEffect = effect;
  chimeHour = hour;
  chimeStartMs = millis();
  chimeDurationMs = (effect == CHIME_PULSE_COUNT)
                        ? ((unsigned long)chimeHour * 650UL)
                        : 4000UL;
  chimeActive = true;
  lastAnimFrameMs = 0;

  SERIAL_PRINT("Hourly chime started (hour=");
  SERIAL_PRINT(chimeHour);
  SERIAL_PRINT(", effect=");
  SERIAL_PRINT(chimeModeToString(activeChimeEffect));
  SERIAL_PRINTLN(")");
}

void WordClock::renderChimeFrame(unsigned long elapsedMs) {
  Adafruit_NeoPixel &px = clockDisplayHAL->pixels;
  clockDisplayHAL->clearPixels(false);

  if (activeChimeEffect == CHIME_PULSE_COUNT) {
    unsigned long pulseMs = elapsedMs % 650UL;
    float phase = (pulseMs / 650.0f) * 2.0f * (float)M_PI;
    float intensity = 0.5f * (1.0f - cosf(phase));

    uint8_t bgVal = (uint8_t)(intensity * 45.0f);
    if (bgVal > 0) {
      uint32_t bgColor = px.gamma32(px.ColorHSV(6500, 190, bgVal));
      for (uint8_t y = 0; y < ClockDisplayHAL::HEIGHT; ++y) {
        for (uint8_t x = 0; x < ClockDisplayHAL::WIDTH; ++x) {
          clockDisplayHAL->setPixel(x, y, bgColor);
        }
      }
    }

    uint8_t fgVal = (uint8_t)(40 + intensity * 215.0f);
    uint32_t fgColor = px.gamma32(px.ColorHSV(7500, 160, fgVal));
    clockDisplayHAL->displayWord("HOUR_" + String(chimeHour), fgColor);
    clockDisplayHAL->displayWord("OCLOCK", fgColor);
  } else if (activeChimeEffect == CHIME_RIPPLE) {
    float radius = (elapsedMs / 4000.0f) * 14.0f;
    for (uint8_t y = 0; y < ClockDisplayHAL::HEIGHT; ++y) {
      for (uint8_t x = 0; x < ClockDisplayHAL::WIDTH; ++x) {
        float dx = x - 5.5f;
        float dy = y - 5.0f;
        float dist = sqrtf(dx * dx + dy * dy);
        float wave = 0.5f + 0.5f * cosf((dist - radius) * 1.4f);
        uint16_t hue =
            (uint16_t)((elapsedMs * 16UL) + (uint32_t)(dist * 4500.0f));
        uint8_t val = (uint8_t)(wave * wave * 255.0f);
        clockDisplayHAL->setPixel(x, y, px.gamma32(px.ColorHSV(hue, 225, val)));
      }
    }
  } else if (activeChimeEffect == CHIME_SPARKLE) {
    for (uint8_t y = 0; y < ClockDisplayHAL::HEIGHT; ++y) {
      for (uint8_t x = 0; x < ClockDisplayHAL::WIDTH; ++x) {
        float t = elapsedMs * 0.012f + (x * 2.1f + y * 3.7f);
        float s = 0.5f + 0.5f * sinf(t) * cosf(t * 0.7f + y);
        if (s > 0.55f) {
          uint16_t hue =
              (uint16_t)((x * 5400 + y * 4100 + elapsedMs * 18) & 0xFFFF);
          uint8_t val = (uint8_t)(((s - 0.55f) / 0.45f) * 255.0f);
          clockDisplayHAL->setPixel(x, y,
                                    px.gamma32(px.ColorHSV(hue, 200, val)));
        }
      }
    }
  } else if (activeChimeEffect == CHIME_SWEEP) {
    float progress = elapsedMs / 4000.0f;
    float headX =
        (progress < 0.5f)
            ? (progress * 2.0f * (ClockDisplayHAL::WIDTH - 1))
            : ((1.0f - progress) * 2.0f * (ClockDisplayHAL::WIDTH - 1));
    for (uint8_t x = 0; x < ClockDisplayHAL::WIDTH; ++x) {
      float dist = fabsf((float)x - headX);
      if (dist < 2.6f) {
        uint8_t val = (uint8_t)((1.0f - dist / 2.6f) * 255.0f);
        uint16_t hue = (uint16_t)((elapsedMs * 14UL + x * 3000UL) & 0xFFFF);
        uint32_t c = px.gamma32(px.ColorHSV(hue, 220, val));
        for (uint8_t y = 0; y < ClockDisplayHAL::HEIGHT; ++y) {
          clockDisplayHAL->setPixel(x, y, c);
        }
      }
    }
  }

  clockDisplayHAL->show();
}

void WordClock::renderWifiSearchTrail(unsigned long nowMs) {
  static const char *const SERPENTINE_WORDS[] = {
      "IT",      "IS",                          // Row 0 (L -> R)
      "FIFTEEN",                                // Row 1 (R -> L)
      "TWENTY",  "FIVE",                        // Row 2 (L -> R)
      "TEN",     "THIRTY",                      // Row 3 (R -> L)
      "MINUTES",                                // Row 4 (L -> R)
      "HOUR_4",  "TO",      "PAST",             // Row 5 (R -> L)
      "HOUR_7",  "HOUR_12",                     // Row 6 (L -> R)
      "HOUR_2",  "HOUR_5",  "HOUR_9",           // Row 7 (R -> L)
      "HOUR_8",  "HOUR_11",                     // Row 8 (L -> R)
      "HOUR_1",  "HOUR_3",  "HOUR_6",           // Row 9 (R -> L)
      "HOUR_10", "OCLOCK"                       // Row 10 (L -> R)
  };
  static const int WORD_COUNT =
      sizeof(SERPENTINE_WORDS) / sizeof(SERPENTINE_WORDS[0]);

  const float stepMs = 175.0f;
  const float totalSteps = (float)WORD_COUNT + 3.0f; // Allow trail to fade after OCLOCK
  float pos = fmodf((float)nowMs / stepMs, totalSteps);

  Adafruit_NeoPixel &px = clockDisplayHAL->pixels;
  clockDisplayHAL->clearPixels(false);

  // Draw from oldest dimmed word toward the leading word so overlapping letters
  // (e.g. PAST / TO) keep the brighter active word on top.
  int maxIdx = (int)ceilf(pos + 0.35f);
  if (maxIdx >= WORD_COUNT) {
    maxIdx = WORD_COUNT - 1;
  }
  int minIdx = (int)floorf(pos - 3.0f);
  if (minIdx < 0) {
    minIdx = 0;
  }

  for (int i = minIdx; i <= maxIdx; ++i) {
    float delta = pos - (float)i;
    float intensity = 0.0f;
    if (delta >= -0.35f && delta < 0.0f) {
      intensity = (delta + 0.35f) / 0.35f;
    } else if (delta >= 0.0f && delta < 0.65f) {
      intensity = 1.0f;
    } else if (delta >= 0.65f && delta <= 3.0f) {
      float decay = 1.0f - (delta - 0.65f) / 2.35f;
      intensity = decay * decay;
    }

    if (intensity > 0.02f) {
      // Soft cyan-blue head shifting deeper blue as each word dims behind it
      uint16_t hue = (uint16_t)(34000 + (int)(fmaxf(0.0f, delta) * 2800.0f));
      uint8_t sat = (delta < 0.5f) ? 175 : 235;
      uint8_t val = (uint8_t)(intensity * 255.0f);
      uint32_t col = px.gamma32(px.ColorHSV(hue, sat, val));
      clockDisplayHAL->displayWord(SERPENTINE_WORDS[i], col);
    }
  }

  clockDisplayHAL->show();
}

void WordClock::triggerAlarm(unsigned long durationMs) {
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  chimeActive = false;
  testMode = false;
  alarmActive = true;
  alarmStartMs = millis();
  alarmDurationMs = durationMs;
  lastAnimFrameMs = 0;
  currentWordsReadable = "ALARM RINGING!";
  SERIAL_PRINTLN("Custom alarm triggered!");
}

void WordClock::checkAlarms(const struct tm &currentTime) {
  if (alarmCount <= 0 || alarmActive) {
    return;
  }
  int minOfDay = currentTime.tm_hour * 60 + currentTime.tm_min;
  if (currentTime.tm_yday == lastAlarmYday &&
      minOfDay == lastAlarmMinuteOfDay) {
    return;
  }

  uint8_t dayBit = (uint8_t)(1U << (currentTime.tm_wday & 7));
  bool matched = false;
  bool modified = false;

  for (int i = 0; i < alarmCount; ++i) {
    if (!alarms[i].enabled) {
      continue;
    }
    if (alarms[i].hour == currentTime.tm_hour &&
        alarms[i].minute == currentTime.tm_min) {
      if (alarms[i].daysMask == 0 || (alarms[i].daysMask & dayBit) != 0) {
        matched = true;
        if (alarms[i].daysMask == 0) {
          alarms[i].enabled = false;
          modified = true;
        }
      }
    }
  }

  if (matched) {
    lastAlarmYday = currentTime.tm_yday;
    lastAlarmMinuteOfDay = minOfDay;
    if (modified) {
      saveAlarms();
    }
    triggerAlarm(10000UL);
  }
}

void WordClock::renderAlarmFrame(unsigned long elapsedMs) {
  Adafruit_NeoPixel &px = clockDisplayHAL->pixels;
  unsigned long phaseMs = elapsedMs % 500UL;
  float wave = 0.5f * (1.0f - cosf((phaseMs / 500.0f) * 2.0f * (float)M_PI));
  uint8_t bgVal = (uint8_t)(15 + wave * 140.0f);
  uint32_t bgCol = px.gamma32(px.ColorHSV(3500, 220, bgVal));
  uint32_t wordCol = px.gamma32(px.ColorHSV(9000, 90, 255));

  for (uint8_t y = 0; y < ClockDisplayHAL::HEIGHT; ++y) {
    for (uint8_t x = 0; x < ClockDisplayHAL::WIDTH; ++x) {
      clockDisplayHAL->setPixel(x, y, bgCol);
    }
  }
  for (int i = 0; i < activeWordCount; ++i) {
    clockDisplayHAL->displayWord(activeWords[i], wordCol);
  }
  clockDisplayHAL->show();
}

void WordClock::updateAnimation() {
  unsigned long now = millis();

  if (buzzerController) {
    unsigned long buzElapsed =
        alarmActive ? (now - alarmStartMs)
                    : (chimeActive ? (now - chimeStartMs) : 0);
    buzzerController->update(chimeActive, (int)activeChimeEffect, buzElapsed,
                             alarmActive);
  }

  if (alarmActive) {
    if (now - lastAnimFrameMs < 35) {
      return;
    }
    lastAnimFrameMs = now;
    unsigned long elapsed = now - alarmStartMs;
    if (elapsed >= alarmDurationMs) {
      stopAlarm();
    } else {
      renderAlarmFrame(elapsed);
    }
    return;
  }

  if (gifPlaying) {
    if ((long)(now - nextGifFrameMs) >= 0) {
      int delayMs = 80;
      if (gifPlayer->stepPlayback(delayMs)) {
        nextGifFrameMs = now + (unsigned long)delayMs;
      } else {
        gifPlayer->stopPlayback();
        gifPlaying = false;
        displayTime(true);
      }
    }
    return;
  }

  if (now - lastAnimFrameMs < 35) {
    return;
  }

  if (chimeActive) {
    lastAnimFrameMs = now;
    unsigned long elapsed = now - chimeStartMs;
    if (elapsed >= chimeDurationMs) {
      chimeActive = false;
      if (buzzerController) {
        buzzerController->stop();
      }
      displayTime(true);
    } else {
      renderChimeFrame(elapsed);
    }
    return;
  }

  if (!displayEnabled || testMode) {
    return;
  }

  if (!networkManager->isTimeSynced()) {
    if (!networkManager->isWifiConnectTimedOut()) {
      lastAnimFrameMs = now;
      renderWifiSearchTrail(now);
    }
    return;
  }

  if (!isAnimatedMode() || activeWordCount <= 0) {
    return;
  }

  lastAnimFrameMs = now;
  renderActiveWords(false);
}

void WordClock::displayTime(bool forceRedraw) {
  if (networkManager->isTimeSynced() && !alarmActive) {
    struct tm alarmNow = networkManager->getLocalTimeStruct();
    checkAlarms(alarmNow);
  }

  if (testMode || alarmActive || chimeActive || gifPlaying) {
    return;
  }

  if (!displayEnabled) {
    if (forceRedraw || allLastHighlightedWords != "OFF") {
      clockDisplayHAL->clearPixels(true);
      allLastHighlightedWords = "OFF";
      currentWordsReadable = "DISPLAY OFF";
      activeWordCount = 0;
    }
    return;
  }

  if (!networkManager->isTimeSynced()) {
    if (networkManager->isWifiConnectTimedOut()) {
      if (forceRedraw || allLastHighlightedWords != "WIFI_TIMEOUT_OFF") {
        clockDisplayHAL->clearPixels(true);
        allLastHighlightedWords = "WIFI_TIMEOUT_OFF";
        currentWordsReadable = "DISPLAY OFF (NO WIFI)";
        activeWordCount = 0;
      }
    } else {
      allLastHighlightedWords = "WIFI_SEARCH";
      currentWordsReadable = networkManager->isConnected()
                                 ? "SYNCING NTP TIME..."
                                 : "SEARCHING FOR WIFI...";
    }
    return;
  }

  struct tm currentTime = networkManager->getLocalTimeStruct();
  int hour = currentTime.tm_hour % 12;
  if (hour == 0)
    hour = 12;
  int minute = currentTime.tm_min;

  if (hour != lastHour && minute == 0) {
    lastHour = hour;
    startHourlyChime(hour, false);
    if (chimeActive) {
      return;
    }
  }

  String allHighlightedWords = "ITIS";
  String readable = "IT IS ";

  if (minute < 5) {
    allHighlightedWords += "OCLOCK";
  } else if (minute < 35) {
    allHighlightedWords += "PASTMINUTES";
  } else {
    allHighlightedWords += "TOMINUTES";
    hour = (hour + 1) % 12;
    if (hour == 0)
      hour = 12;
  }

  String minWord = getMinutesWord(minute);
  String hourWord = "HOUR_" + String(hour);
  allHighlightedWords += minWord;
  allHighlightedWords += hourWord;

  if (minute < 5) {
    readable += hourWord + " OCLOCK";
  } else if (minute < 35) {
    readable += minWord + " MINUTES PAST " + hourWord;
  } else {
    readable += minWord + " MINUTES TO " + hourWord;
  }
  currentWordsReadable = readable;

  if (!forceRedraw && allLastHighlightedWords == allHighlightedWords) {
    return;
  }

  activeWordCount = 0;
  activeWords[activeWordCount++] = "IT";
  activeWords[activeWordCount++] = "IS";

  if (minute < 5) {
    activeWords[activeWordCount++] = "OCLOCK";
  } else if (minute < 35) {
    activeWords[activeWordCount++] = "PAST";
    activeWords[activeWordCount++] = "MINUTES";
    activeWords[activeWordCount++] = minWord;
  } else {
    activeWords[activeWordCount++] = "TO";
    activeWords[activeWordCount++] = "MINUTES";
    activeWords[activeWordCount++] = minWord;
  }

  activeWords[activeWordCount++] = hourWord;
  allLastHighlightedWords = allHighlightedWords;

  renderActiveWords(true);
}

void WordClock::setDisplayEnabled(bool enabled) {
  displayEnabled = enabled;
  testMode = false;
  chimeActive = false;
  alarmActive = false;
  if (buzzerController) {
    buzzerController->stop();
  }
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  saveSettings();
  displayTime(true);
}

void WordClock::setBrightness(uint8_t brightness) {
  clockDisplayHAL->setBrightness(brightness, false);
  saveSettings();
  if (testMode || gifPlaying) {
    clockDisplayHAL->show();
  } else if (!chimeActive) {
    displayTime(true);
  }
}

void WordClock::setColorSettings(const String &mode, uint32_t color) {
  colorMode = parseColorMode(mode);
  solidColor = color;
  saveSettings();
  if (!testMode && displayEnabled && !chimeActive && !gifPlaying) {
    displayTime(true);
  }
}

void WordClock::setChimeMode(const String &mode) {
  chimeMode = parseChimeMode(mode);
  saveSettings();
}

void WordClock::setBuzzerSettings(bool enabled, bool isActiveBuzzer) {
  if (buzzerController) {
    buzzerController->setEnabled(enabled);
    buzzerController->setActiveType(isActiveBuzzer);
  }
  saveSettings();
}

void WordClock::testBuzzer() {
  if (buzzerController) {
    buzzerController->playTestBeep();
  }
}

void WordClock::testHourlyChime() {
  alarmActive = false;
  testMode = false;
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  int h = 3;
  if (networkManager->isTimeSynced()) {
    struct tm t = networkManager->getLocalTimeStruct();
    h = t.tm_hour % 12;
    if (h == 0)
      h = 12;
  }
  startHourlyChime(h, true);
}

bool WordClock::addAlarm(uint8_t hour, uint8_t minute, uint8_t daysMask,
                         bool enabled) {
  if (hour > 23 || minute > 59 || alarmCount >= MAX_ALARMS) {
    return false;
  }
  alarms[alarmCount].enabled = enabled;
  alarms[alarmCount].hour = hour;
  alarms[alarmCount].minute = minute;
  alarms[alarmCount].daysMask = (uint8_t)(daysMask & 0x7F);
  alarmCount++;
  saveAlarms();
  return true;
}

bool WordClock::setAlarmEnabled(int index, bool enabled) {
  if (index < 0 || index >= alarmCount) {
    return false;
  }
  alarms[index].enabled = enabled;
  saveAlarms();
  return true;
}

bool WordClock::removeAlarm(int index) {
  if (index < 0 || index >= alarmCount) {
    return false;
  }
  for (int i = index; i < alarmCount - 1; ++i) {
    alarms[i] = alarms[i + 1];
  }
  alarmCount--;
  alarms[alarmCount] = {false, 7, 0, 0};
  saveAlarms();
  return true;
}

void WordClock::stopAlarm() {
  if (!alarmActive) {
    return;
  }
  alarmActive = false;
  if (buzzerController) {
    buzzerController->stop();
  }
  displayTime(true);
}

void WordClock::testAlarm() {
  triggerAlarm(10000UL);
}

void WordClock::playGifNow() {
  if (!gifPlayer->hasGIF()) {
    SERIAL_PRINTLN("No custom GIF uploaded yet.");
    return;
  }
  chimeActive = false;
  alarmActive = false;
  testMode = false;
  if (gifPlayer->startPlayback()) {
    gifPlaying = true;
    nextGifFrameMs = millis();
    currentWordsReadable = "PLAYING CUSTOM GIF";
  }
}

void WordClock::stopGif() {
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  displayTime(true);
}

void WordClock::clearCustomGif() {
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  gifPlayer->clearGIF();
  displayTime(true);
}

void WordClock::testWord(const String &word) {
  chimeActive = false;
  alarmActive = false;
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  testMode = true;
  clockDisplayHAL->clearPixels(false);
  uint32_t testCol = (colorMode == COLOR_SOLID || colorMode == COLOR_BREATHING)
                         ? solidColor
                         : 0xFFFFFF;
  clockDisplayHAL->displayWord(word, testCol);
  clockDisplayHAL->show();
  currentWordsReadable = "TEST: " + word;
}

void WordClock::testAllLeds() {
  chimeActive = false;
  alarmActive = false;
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  testMode = true;
  uint32_t testCol = (colorMode == COLOR_SOLID || colorMode == COLOR_BREATHING)
                         ? solidColor
                         : 0xFFFFFF;
  clockDisplayHAL->fillAll(testCol);
  currentWordsReadable = "TEST: ALL LEDS";
}

void WordClock::clearDisplay() {
  chimeActive = false;
  alarmActive = false;
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  testMode = true;
  clockDisplayHAL->clearPixels(true);
  currentWordsReadable = "TEST: CLEARED";
}

void WordClock::resumeClock() {
  chimeActive = false;
  alarmActive = false;
  if (buzzerController) {
    buzzerController->stop();
  }
  if (gifPlaying) {
    gifPlayer->stopPlayback();
    gifPlaying = false;
  }
  testMode = false;
  displayTime(true);
}

bool WordClock::isDisplayEnabled() const { return displayEnabled; }

uint8_t WordClock::getBrightness() const {
  return clockDisplayHAL->getBrightness();
}

String WordClock::getColorMode() const { return colorModeToString(colorMode); }

String WordClock::getChimeMode() const { return chimeModeToString(chimeMode); }

bool WordClock::isBuzzerEnabled() const {
  return buzzerController ? buzzerController->isEnabled() : false;
}

bool WordClock::isBuzzerActiveType() const {
  return buzzerController ? buzzerController->isActiveType() : false;
}

bool WordClock::isSolidColorMode() const { return colorMode == COLOR_SOLID; }

uint32_t WordClock::getSolidColor() const { return solidColor; }

bool WordClock::isGifReady() const { return gifPlayer->hasGIF(); }

bool WordClock::isGifPlaying() const { return gifPlaying; }

size_t WordClock::getGifSize() const { return gifPlayer->getGifSize(); }

bool WordClock::isTestMode() const { return testMode; }

bool WordClock::isAlarmRinging() const { return alarmActive; }

int WordClock::getAlarmCount() const { return alarmCount; }

AlarmEntry WordClock::getAlarm(int index) const {
  if (index >= 0 && index < alarmCount) {
    return alarms[index];
  }
  return {false, 7, 0, 0};
}

String WordClock::getCurrentWords() const { return currentWordsReadable; }

String WordClock::getCurrentTimeString() const {
  if (!networkManager->isTimeSynced()) {
    return "--:--:--";
  }
  struct tm t = networkManager->getLocalTimeStruct();
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  return String(buf);
}
