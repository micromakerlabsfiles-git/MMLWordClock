#ifndef WORDCLOCK_H
#define WORDCLOCK_H

#include "BuzzerController.h"
#include "ClockDisplayHAL.h"
#include "GifPlayer.h"
#include "NetworkManager.h"
#include <Arduino.h>
#include <Preferences.h>

enum ColorMode {
  COLOR_RANDOM = 0,
  COLOR_SOLID,
  COLOR_AURA,
  COLOR_BREATHING,
  COLOR_FAIRY,
  COLOR_AURORA,
  COLOR_SUNSET,
  COLOR_CYBER
};

enum ChimeMode {
  CHIME_PULSE_COUNT = 0,
  CHIME_RIPPLE,
  CHIME_SPARKLE,
  CHIME_SWEEP,
  CHIME_OFF
};

struct AlarmEntry {
  bool enabled;
  uint8_t hour;     // 0-23
  uint8_t minute;   // 0-59
  uint8_t daysMask; // bit 0=Sun..6=Sat (0 = one-time alarm)
};

class WordClock {
public:
  static const int MAX_ALARMS = 5;

  WordClock(ClockDisplayHAL *clockDisplayHAL, NetworkManager *networkManager,
            GifPlayer *gifPlayer, BuzzerController *buzzerController);
  void setup();
  void displayTime(bool forceRedraw = false);
  void updateAnimation();

  void setDisplayEnabled(bool enabled);
  void setBrightness(uint8_t brightness);
  void setColorSettings(const String &mode, uint32_t color);
  void setChimeMode(const String &mode);
  void setBuzzerSettings(bool enabled, bool isActiveBuzzer);
  void testBuzzer();
  void testHourlyChime();
  bool addAlarm(uint8_t hour, uint8_t minute, uint8_t daysMask,
                bool enabled = true);
  bool setAlarmEnabled(int index, bool enabled);
  bool removeAlarm(int index);
  void stopAlarm();
  void testAlarm();
  void playGifNow();
  void stopGif();
  void clearCustomGif();
  void testWord(const String &word);
  void testAllLeds();
  void clearDisplay();
  void resumeClock();

  bool isDisplayEnabled() const;
  uint8_t getBrightness() const;
  String getColorMode() const;
  String getChimeMode() const;
  bool isBuzzerEnabled() const;
  bool isBuzzerActiveType() const;
  bool isSolidColorMode() const;
  uint32_t getSolidColor() const;
  bool isGifReady() const;
  bool isGifPlaying() const;
  size_t getGifSize() const;
  bool isTestMode() const;
  bool isAlarmRinging() const;
  int getAlarmCount() const;
  AlarmEntry getAlarm(int index) const;
  String getCurrentWords() const;
  String getCurrentTimeString() const;

private:
  static const int MAX_ACTIVE_WORDS = 6;

  int lastHour;
  String allLastHighlightedWords;
  String currentWordsReadable;
  String activeWords[MAX_ACTIVE_WORDS];
  uint32_t randomWordColors[MAX_ACTIVE_WORDS];
  int activeWordCount;

  ClockDisplayHAL *clockDisplayHAL;
  NetworkManager *networkManager;
  GifPlayer *gifPlayer;
  BuzzerController *buzzerController;
  bool displayEnabled;
  ColorMode colorMode;
  ChimeMode chimeMode;
  uint32_t solidColor;
  bool testMode;
  unsigned long lastAnimFrameMs;

  bool chimeActive;
  ChimeMode activeChimeEffect;
  int chimeHour;
  unsigned long chimeStartMs;
  unsigned long chimeDurationMs;

  bool gifPlaying;
  unsigned long nextGifFrameMs;

  AlarmEntry alarms[MAX_ALARMS];
  int alarmCount;
  bool alarmActive;
  unsigned long alarmStartMs;
  unsigned long alarmDurationMs;
  int lastAlarmYday;
  int lastAlarmMinuteOfDay;

  void loadSettings();
  void saveSettings();
  void saveAlarms();
  void checkAlarms(const struct tm &currentTime);
  void triggerAlarm(unsigned long durationMs);
  void renderAlarmFrame(unsigned long elapsedMs);
  String getMinutesWord(int minute);
  uint32_t getRandomColor();
  uint32_t computePixelColor(uint8_t x, uint8_t y, int wordIdx,
                             unsigned long nowMs);
  void renderActiveWords(bool rerollRandomColors);
  void startHourlyChime(int hour, bool forcePreview = false);
  void renderChimeFrame(unsigned long elapsedMs);
  void renderWifiSearchTrail(unsigned long nowMs);
  bool isAnimatedMode() const;

  static ColorMode parseColorMode(const String &mode);
  static String colorModeToString(ColorMode mode);
  static ChimeMode parseChimeMode(const String &mode);
  static String chimeModeToString(ChimeMode mode);
};

#endif
