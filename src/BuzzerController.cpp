#include "BuzzerController.h"

BuzzerController::BuzzerController(uint8_t pin)
    : pin(pin), enabled(true), activeBuzzer(false), testBeepActive(false),
      testBeepStartMs(0), currentFreq(0), currentActiveOn(false) {}

void BuzzerController::setup() {
  configureHardware();
  silence();
}

void BuzzerController::configureHardware() {
  silence();
  if (activeBuzzer) {
    ledcDetachPin(pin);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  } else {
    ledcSetup(LEDC_CHANNEL, 2000, 8);
    ledcAttachPin(pin, LEDC_CHANNEL);
    ledcWrite(LEDC_CHANNEL, 0);
  }
}

void BuzzerController::setEnabled(bool isEnabled) {
  enabled = isEnabled;
  if (!enabled) {
    testBeepActive = false;
    silence();
  }
}

void BuzzerController::setActiveType(bool isActiveBuzzer) {
  if (activeBuzzer != isActiveBuzzer) {
    activeBuzzer = isActiveBuzzer;
    configureHardware();
  }
}

bool BuzzerController::isEnabled() const { return enabled; }

bool BuzzerController::isActiveType() const { return activeBuzzer; }

void BuzzerController::playTestBeep() {
  if (!enabled) {
    return;
  }
  testBeepActive = true;
  testBeepStartMs = millis();
}

void BuzzerController::stop() {
  testBeepActive = false;
  silence();
}

void BuzzerController::setToneFreq(unsigned int freqHz) {
  if (freqHz == 0) {
    silence();
    return;
  }
  if (activeBuzzer) {
    if (!currentActiveOn) {
      digitalWrite(pin, HIGH);
      currentActiveOn = true;
    }
  } else {
    if (currentFreq != freqHz) {
      ledcWriteTone(LEDC_CHANNEL, freqHz);
      currentFreq = freqHz;
    }
  }
}

void BuzzerController::silence() {
  if (activeBuzzer) {
    if (currentActiveOn) {
      digitalWrite(pin, LOW);
      currentActiveOn = false;
    }
  } else {
    if (currentFreq != 0) {
      ledcWriteTone(LEDC_CHANNEL, 0);
      ledcWrite(LEDC_CHANNEL, 0);
      currentFreq = 0;
    }
  }
}

void BuzzerController::updateCuckooCall(unsigned long localMs) {
  // Classic cuckoo clock descending minor-third call ("Cuck-oo!"): C6 -> A5
  if (localMs < 110UL) {
    setToneFreq(1047); // C6 ("Cuck")
  } else if (localMs < 180UL) {
    silence(); // crisp gap between syllables
  } else if (localMs < 430UL) {
    setToneFreq(880); // A5 ("oo")
  } else {
    silence();
  }
}

void BuzzerController::updateAlarmTone(unsigned long elapsedMs) {
  // Repeating 1-second alarm cadence: 4 crisp pulses + short rest
  unsigned long t = elapsedMs % 1000UL;
  if (t < 110UL) {
    setToneFreq(1760); // A6
  } else if (t < 180UL) {
    silence();
  } else if (t < 290UL) {
    setToneFreq(1760);
  } else if (t < 360UL) {
    silence();
  } else if (t < 470UL) {
    setToneFreq(2093); // C7
  } else if (t < 540UL) {
    silence();
  } else if (t < 670UL) {
    setToneFreq(2093);
  } else {
    silence();
  }
}

void BuzzerController::update(bool chimeActive, int chimeMode,
                              unsigned long elapsedMs, bool alarmActive) {
  if (alarmActive) {
    updateAlarmTone(elapsedMs);
    return;
  }

  if (testBeepActive) {
    unsigned long t = millis() - testBeepStartMs;
    if (t < 450UL) {
      updateCuckooCall(t);
    } else {
      testBeepActive = false;
      silence();
    }
    return;
  }

  if (!enabled || !chimeActive) {
    silence();
    return;
  }

  // chimeMode 0 = CHIME_PULSE_COUNT (650ms per hour pulse: 1-12x cuckoo calls)
  if (chimeMode == 0) {
    updateCuckooCall(elapsedMs % 650UL);
    return;
  }

  // Animated 4s chime effects (ripple / sparkle / sweep): 3 cuckoo calls
  if (elapsedMs < 2550UL) {
    updateCuckooCall(elapsedMs % 850UL);
  } else {
    silence();
  }
}
