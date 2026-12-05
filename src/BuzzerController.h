#ifndef BUZZER_CONTROLLER_H
#define BUZZER_CONTROLLER_H

#include <Arduino.h>

class BuzzerController {
public:
  BuzzerController(uint8_t pin);
  void setup();
  void setEnabled(bool enabled);
  void setActiveType(bool isActiveBuzzer);
  void playTestBeep();
  void stop();
  void update(bool chimeActive, int chimeMode, unsigned long elapsedMs,
              bool alarmActive = false);

  bool isEnabled() const;
  bool isActiveType() const;

private:
  static const uint8_t LEDC_CHANNEL = 0;

  uint8_t pin;
  bool enabled;
  bool activeBuzzer;
  bool testBeepActive;
  unsigned long testBeepStartMs;
  unsigned int currentFreq;
  bool currentActiveOn;

  void configureHardware();
  void updateCuckooCall(unsigned long localMs);
  void updateAlarmTone(unsigned long elapsedMs);
  void setToneFreq(unsigned int freqHz);
  void silence();
};

#endif
