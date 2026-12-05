#ifndef CLOCKDISPLAYHAL_H
#define CLOCKDISPLAYHAL_H

#include <Adafruit_NeoPixel.h>

class ClockDisplayHAL
{
public:
    static const uint16_t WIDTH = 12;
    static const uint16_t HEIGHT = 11;
    static const uint16_t NUM_LEDS = WIDTH * HEIGHT;

    ClockDisplayHAL(uint8_t pin, uint8_t brightness);
    Adafruit_NeoPixel pixels;
    void setup();
    void displayWord(const String &word, uint32_t color);
    bool getWordBounds(const String &word, uint8_t &y, uint8_t &startX, uint8_t &endX) const;
    void setPixel(uint8_t x, uint8_t y, uint32_t color);
    void fillAll(uint32_t color);
    void setBrightness(uint8_t newBrightness, bool showNow = true);
    uint8_t getBrightness() const;
    void clearPixels(bool show = true);
    void show();

private:
    uint8_t brightness;

    static const struct WordMapping
    {
        const char *word;
        uint8_t y;
        uint8_t startX;
        uint8_t endX;
    } WORDS_TO_LEDS[];

    uint16_t cartesianToWordClockLEDStripIndex(uint8_t x, uint8_t y);
};

#endif
