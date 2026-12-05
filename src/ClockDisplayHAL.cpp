#include "ClockDisplayHAL.h"

ClockDisplayHAL::WordMapping const ClockDisplayHAL::WORDS_TO_LEDS[] = {
    {"HOUR_1", 9, 8, 10},      {"HOUR_2", 7, 9, 11},  {"HOUR_3", 9, 3, 7},
    {"HOUR_4", 5, 7, 10},      {"HOUR_5", 7, 4, 7},   {"HOUR_6", 9, 0, 2},
    {"HOUR_7", 6, 0, 4},       {"HOUR_8", 8, 0, 4},   {"HOUR_9", 7, 0, 3},
    {"HOUR_10", 10, 0, 2},     {"HOUR_11", 8, 6, 11}, {"HOUR_12", 6, 6, 11},
    {"OCLOCK", 10, 6, 11},     {"PAST", 5, 0, 3},     {"TO", 5, 3, 4},
    {"MINUTES", 4, 0, 6},      {"THIRTY", 3, 0, 5},   {"TWENTY", 2, 0, 5},
    {"TWENTYFIVE", 2, 0, 9},   {"FIVE", 2, 6, 9},     {"TEN", 3, 7, 9},
    {"FIFTEEN", 1, 2, 8},      {"IS", 0, 3, 4},       {"IT", 0, 0, 1}};

ClockDisplayHAL::ClockDisplayHAL(uint8_t pin, uint8_t brightness)
    : pixels(NUM_LEDS, pin, NEO_GRB + NEO_KHZ800), brightness(brightness) {}

void ClockDisplayHAL::setup() {
  pixels.setBrightness(brightness);
  pixels.begin();
  pixels.show();
}

void ClockDisplayHAL::setBrightness(uint8_t newBrightness, bool showNow) {
  brightness = newBrightness;
  pixels.setBrightness(brightness);
  if (showNow) {
    pixels.show();
  }
}

uint8_t ClockDisplayHAL::getBrightness() const { return brightness; }

void ClockDisplayHAL::fillAll(uint32_t color) {
  for (uint16_t i = 0; i < NUM_LEDS; ++i) {
    pixels.setPixelColor(i, color);
  }
  pixels.show();
}

bool ClockDisplayHAL::getWordBounds(const String &word, uint8_t &y, uint8_t &startX,
                                    uint8_t &endX) const {
  for (const auto &mapping : WORDS_TO_LEDS) {
    if (word.equals(mapping.word)) {
      y = mapping.y;
      startX = mapping.startX;
      endX = mapping.endX;
      return true;
    }
  }
  return false;
}

void ClockDisplayHAL::displayWord(const String &word, uint32_t color) {
  uint8_t y = 0, startX = 0, endX = 0;
  if (getWordBounds(word, y, startX, endX)) {
    for (uint8_t x = startX; x <= endX; ++x) {
      setPixel(x, y, color);
    }
  }
}

uint16_t ClockDisplayHAL::cartesianToWordClockLEDStripIndex(uint8_t x,
                                                            uint8_t y) {
  if (x >= WIDTH || y >= HEIGHT) {
    return 0;
  }

  // Vertical serpentine: 12 columns of 11 LEDs each.
  // Din starts at top-left 'I' (x=0, y=0) and ends at top-right 'A' (x=11, y=0).
  if (x % 2 == 0) {
    return (uint16_t)x * HEIGHT + y;
  } else {
    return (uint16_t)x * HEIGHT + (HEIGHT - 1 - y);
  }
}

void ClockDisplayHAL::setPixel(uint8_t x, uint8_t y, uint32_t color) {
  if (x >= WIDTH || y >= HEIGHT) {
    return;
  }
  uint16_t index = cartesianToWordClockLEDStripIndex(x, y);
  pixels.setPixelColor(index, color);
}

void ClockDisplayHAL::clearPixels(bool show) {
  pixels.clear();
  if (show) {
    pixels.show();
  }
}

void ClockDisplayHAL::show() { pixels.show(); }