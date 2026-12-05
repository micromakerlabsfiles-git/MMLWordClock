#include "GifPlayer.h"
#include "SerialHelper.h"

#define BRIGHT_SHIFT 0
#define CUSTOM_GIF_PATH "/custom.gif"

GifPlayer *GifPlayer::instance = nullptr;

GifPlayer::GifPlayer(ClockDisplayHAL *clockDisplayHAL)
    : clockDisplayHAL(clockDisplayHAL) {
  gif.begin(GIF_PALETTE_RGB888);
  instance = this;
}

void GifPlayer::setup() {
  fsReady = LittleFS.begin(true);
  if (!fsReady) {
    SERIAL_PRINTLN("LittleFS mount failed.");
    return;
  }

  if (LittleFS.exists(CUSTOM_GIF_PATH)) {
    File f = LittleFS.open(CUSTOM_GIF_PATH, "r");
    if (f) {
      size_t size = f.size();
      if (size > 0 && size <= MAX_GIF_BYTES) {
        uint8_t *buf = (uint8_t *)malloc(size);
        if (buf != nullptr) {
          size_t readBytes = f.read(buf, size);
          if (readBytes == size && gif.open(buf, size, GIFDraw) != 0) {
            canvasWidth = gif.getCanvasWidth();
            canvasHeight = gif.getCanvasHeight();
            gif.close();
            gifData = buf;
            gifDataSize = size;
            SERIAL_PRINT("Loaded custom GIF from LittleFS (bytes=");
            SERIAL_PRINT(gifDataSize);
            SERIAL_PRINTLN(")");
          } else {
            free(buf);
          }
        }
      }
      f.close();
    }
  }
}

bool GifPlayer::saveAndLoadGIF(const uint8_t *data, size_t size) {
  if (data == nullptr || size == 0 || size > MAX_GIF_BYTES) {
    return false;
  }

  stopPlayback();

  uint8_t *newBuf = (uint8_t *)malloc(size);
  if (newBuf == nullptr && gifData != nullptr) {
    free(gifData);
    gifData = nullptr;
    gifDataSize = 0;
    newBuf = (uint8_t *)malloc(size);
  }
  if (newBuf == nullptr) {
    lastError = GIF_ERROR_MEMORY;
    SERIAL_PRINTLN("Out of memory allocating GIF buffer.");
    return false;
  }
  memcpy(newBuf, data, size);

  if (gif.open(newBuf, size, GIFDraw) == 0) {
    lastError = gif.getLastError();
    SERIAL_PRINT("Uploaded file is not a valid GIF (err=");
    SERIAL_PRINT(lastError);
    SERIAL_PRINTLN(").");
    free(newBuf);
    return false;
  }
  lastError = GIF_SUCCESS;

  int w = gif.getCanvasWidth();
  int h = gif.getCanvasHeight();
  gif.close();

  if (gifData != nullptr) {
    free(gifData);
  }
  gifData = newBuf;
  gifDataSize = size;
  canvasWidth = w;
  canvasHeight = h;

  if (fsReady) {
    File f = LittleFS.open(CUSTOM_GIF_PATH, "w");
    if (f) {
      f.write(gifData, gifDataSize);
      f.close();
    }
  }

  SERIAL_PRINT("Saved custom GIF (");
  SERIAL_PRINT(canvasWidth);
  SERIAL_PRINT("x");
  SERIAL_PRINT(canvasHeight);
  SERIAL_PRINT(", ");
  SERIAL_PRINT(gifDataSize);
  SERIAL_PRINTLN(" bytes)");
  return true;
}

void GifPlayer::clearGIF() {
  stopPlayback();
  if (gifData != nullptr) {
    free(gifData);
    gifData = nullptr;
  }
  gifDataSize = 0;
  canvasWidth = ClockDisplayHAL::WIDTH;
  canvasHeight = ClockDisplayHAL::HEIGHT;

  if (fsReady && LittleFS.exists(CUSTOM_GIF_PATH)) {
    LittleFS.remove(CUSTOM_GIF_PATH);
  }
}

bool GifPlayer::hasGIF() const {
  return gifData != nullptr && gifDataSize > 0;
}

size_t GifPlayer::getGifSize() const { return gifDataSize; }

int GifPlayer::getCanvasWidth() const { return canvasWidth; }

int GifPlayer::getCanvasHeight() const { return canvasHeight; }

int GifPlayer::getLastError() const { return lastError; }

void GifPlayer::GIFDraw(GIFDRAW *pDraw) {
  if (!instance || !instance->clockDisplayHAL) {
    return;
  }
  ClockDisplayHAL *hal = instance->clockDisplayHAL;
  int cw = instance->canvasWidth > 0 ? instance->canvasWidth : ClockDisplayHAL::WIDTH;
  int ch = instance->canvasHeight > 0 ? instance->canvasHeight : ClockDisplayHAL::HEIGHT;

  uint8_t r, g, b, *s, *p, *pPal = (uint8_t *)pDraw->pPalette;
  int srcY = pDraw->iY + pDraw->y;
  int dstY = (srcY * ClockDisplayHAL::HEIGHT) / ch;
  if (dstY < 0 || dstY >= ClockDisplayHAL::HEIGHT) {
    return;
  }

  s = pDraw->pPixels;
  if (pDraw->ucDisposalMethod == 2) {
    p = &pPal[pDraw->ucBackground * 3];
    r = p[0] >> BRIGHT_SHIFT;
    g = p[1] >> BRIGHT_SHIFT;
    b = p[2] >> BRIGHT_SHIFT;
    for (int x = 0; x < pDraw->iWidth; x++) {
      if (s[x] == pDraw->ucTransparent) {
        int dstX = ((pDraw->iX + x) * ClockDisplayHAL::WIDTH) / cw;
        if (dstX >= 0 && dstX < ClockDisplayHAL::WIDTH) {
          hal->setPixel(dstX, dstY, hal->pixels.Color(r, g, b));
        }
      }
    }
    pDraw->ucHasTransparency = 0;
  }

  if (pDraw->ucHasTransparency) {
    const uint8_t ucTransparent = pDraw->ucTransparent;
    for (int x = 0; x < pDraw->iWidth; x++) {
      if (s[x] != ucTransparent) {
        int dstX = ((pDraw->iX + x) * ClockDisplayHAL::WIDTH) / cw;
        if (dstX >= 0 && dstX < ClockDisplayHAL::WIDTH) {
          p = &pPal[s[x] * 3];
          hal->setPixel(dstX, dstY,
                        hal->pixels.Color(p[0] >> BRIGHT_SHIFT,
                                          p[1] >> BRIGHT_SHIFT,
                                          p[2] >> BRIGHT_SHIFT));
        }
      }
    }
  } else {
    for (int x = 0; x < pDraw->iWidth; x++) {
      int dstX = ((pDraw->iX + x) * ClockDisplayHAL::WIDTH) / cw;
      if (dstX >= 0 && dstX < ClockDisplayHAL::WIDTH) {
        p = &pPal[s[x] * 3];
        hal->setPixel(dstX, dstY,
                      hal->pixels.Color(p[0] >> BRIGHT_SHIFT,
                                        p[1] >> BRIGHT_SHIFT,
                                        p[2] >> BRIGHT_SHIFT));
      }
    }
  }

  if (pDraw->y == pDraw->iHeight - 1) {
    hal->show();
  }
}

bool GifPlayer::startPlayback() {
  if (!hasGIF()) {
    return false;
  }
  stopPlayback();
  if (gif.open(gifData, gifDataSize, GIFDraw) == 0) {
    return false;
  }
  canvasWidth = gif.getCanvasWidth();
  canvasHeight = gif.getCanvasHeight();
  clockDisplayHAL->clearPixels(false);
  playing = true;
  return true;
}

bool GifPlayer::stepPlayback(int &delayMsOut) {
  if (!playing) {
    return false;
  }
  int rc = gif.playFrame(false, &delayMsOut);
  if (rc < 0) {
    return false;
  }
  if (rc == 0) {
    int err = gif.getLastError();
    gif.reset();
    if (err == GIF_EMPTY_FRAME) {
      rc = gif.playFrame(false, &delayMsOut);
      if (rc < 0) {
        return false;
      }
    }
  }
  if (delayMsOut < 20) {
    delayMsOut = 80;
  }
  return true;
}

void GifPlayer::stopPlayback() {
  if (playing) {
    gif.close();
    playing = false;
  }
}

bool GifPlayer::isPlaying() const { return playing; }
