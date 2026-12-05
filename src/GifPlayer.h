#ifndef GIF_PLAYER_H
#define GIF_PLAYER_H

#include "ClockDisplayHAL.h"
#include <AnimatedGIF.h>
#include <Arduino.h>
#include <LittleFS.h>

class GifPlayer {
public:
  static const size_t MAX_GIF_BYTES = 32768;

  GifPlayer(ClockDisplayHAL *clockDisplayHAL);
  void setup();
  bool saveAndLoadGIF(const uint8_t *data, size_t size);
  void clearGIF();

  bool hasGIF() const;
  size_t getGifSize() const;
  int getCanvasWidth() const;
  int getCanvasHeight() const;
  int getLastError() const;

  bool startPlayback();
  bool stepPlayback(int &delayMsOut);
  void stopPlayback();
  bool isPlaying() const;

private:
  ClockDisplayHAL *clockDisplayHAL;
  AnimatedGIF gif;
  uint8_t *gifData = nullptr;
  size_t gifDataSize = 0;
  int canvasWidth = ClockDisplayHAL::WIDTH;
  int canvasHeight = ClockDisplayHAL::HEIGHT;
  bool fsReady = false;
  bool playing = false;
  int lastError = 0;

  static void GIFDraw(GIFDRAW *pDraw);
  static GifPlayer *instance;
};

#endif
