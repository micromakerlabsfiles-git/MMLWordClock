# ESP32-C3 SuperMini Word Clock

A Wi-Fi–connected **12×11 WS2812B (NeoPixel) Word Clock** built with PlatformIO and the Arduino framework for the **ESP32-C3 SuperMini**.

This repository includes:
1. **Browser Firmware Flasher (`index.html` + `manifest.json`):** Flash the 3 pre-built ESP32-C3 binaries (`firmware/bootloader.bin`, `firmware/partitions.bin`, `firmware/firmware.bin`) over USB directly from Chrome or Edge using **ESP Web Tools** (ideal for **GitHub Pages**).
2. **USB Web Controller (`web/index.html`):** Configure Wi-Fi networks, fallback Wi-Fi, mDNS hostname, timezone, brightness, color animations, alarms, hourly chimes, and custom `12×11` GIFs over the browser Web Serial API.
3. **Standalone Wireless Web Dashboard (`http://wordclock.local`):** Hosted directly on the ESP32 via **mDNS + HTTP WebServer** (or offline hotspot `WordClock` at `http://192.168.4.1`) when powered from a 5V supply or battery.
4. **Printable A4 User Manual (`web/manual.html`):** Ready-to-print quick-start sheet with optional Wi-Fi/URL QR code slots.

---

## Quick Start (Flash via Browser — No Coding Required)

> **GitHub Pages:** Enable **Settings → Pages → Deploy from branch (`main` / `root`)** to host the flasher and USB controller directly over HTTPS.

1. Open the hosted `index.html` (or serve locally with `python -m http.server 8000` and open `http://localhost:8000`) in desktop **Google Chrome** or **Microsoft Edge**.
2. Connect your **ESP32-C3 SuperMini** via USB-C and click **Flash ESP32-C3 via USB**.
   - If the board does not enter bootloader mode automatically, hold **BOOT (`GPIO 9`)**, tap **RESET**, then release **BOOT**.
   - Check **Erase device** for a first-time install (or uncheck to keep saved settings on an update).
3. Once flashing completes, click **Open Clock Controller** (redirects to `web/index.html`) to connect over USB Serial and set up your 2.4 GHz Wi-Fi and clock preferences.

### Flash Manifest Offsets (`manifest.json`)

| File | Flash Offset (Hex) | Manifest Offset (Decimal) |
| --- | --- | --- |
| `firmware/bootloader.bin` | `0x0000` | `0` |
| `firmware/partitions.bin` | `0x8000` | `32768` |
| `firmware/firmware.bin` | `0x10000` | `65536` |

---

## Features

- **Browser USB Flasher + Clock Control Hub (`index.html`):** One-click ESP Web Tools flashing via `manifest.json` plus direct navigation to the USB Clock Controller, Wireless Controller, and Printable Manual.
- **Dual Clock Control (USB + Wireless mDNS):**
  - **USB Web Controller (`web/index.html`):** Full live configuration over Web Serial when connected to a PC.
  - **ESP32-Hosted Web Controller (`http://wordclock.local`):** Control everything wirelessly from your phone or computer once on Wi-Fi.
- **Multi-Wi-Fi + Default Fallback:** Stores up to **5 saved 2.4 GHz Wi-Fi networks** in NVS, connects to the strongest reachable saved network, and falls back to an optional configurable **Default Wi-Fi** (`DEFAULT_WIFI_SSID`).
- **Offline Hotspot Fallback:** If no saved/default Wi-Fi is reachable, the clock starts a setup access point **`WordClock`** (password `12345678`) serving the dashboard at **`http://192.168.4.1`** with one-tap **Use Phone Time**.
- **5-Minute Resolution Word Display:** Highlights phrases using `IT IS`, `FIVE`, `TEN`, `FIFTEEN`, `TWENTY`, `TWENTYFIVE`, `THIRTY`, `MINUTES`, `PAST`, `TO`, `OCLOCK`, and `HOUR_1`–`HOUR_12` across 132 RGB LEDs (`12 × 11`).
- **8 Color & Animation Modes:** Random Palette, Solid Color, Aura Flow, Breathing, Fairy Twinkle, Aurora, Sunset Glow, and Cyberpunk Neon.
- **Up to 5 Custom Alarms:** Per-day repeat schedules (`Sun`–`Sat`) or one-time alarms, with 10-second amber pulse + buzzer chime and live test/stop controls.
- **Hourly Chime Effects & Buzzer:** Top-of-the-hour effects (`Hour Count Pulses (1–12×)`, `Radial Ripple Wave`, `Sparkle Burst`, `Curtain Sweep`, or `Off`) synchronized with an optional passive piezo or active buzzer on `GPIO 5` (`BUZZER_PIN`).
- **Automatic IP Timezone & NTP Sync:** Detects UTC offset from public IP (`ip-api.com`) or manual selection from country presets, syncing with `pool.ntp.org`, `time.google.com`, and `time.cloudflare.com`.
- **Power-Saving Wi-Fi Modes:** Enters low-power Wi-Fi Modem Sleep (`WIFI_PS_MIN_MODEM`) after `30` seconds when the webpage is closed and wakes automatically on visit (`Sleep After = 0` by default; set `> 0` minutes for full `WIFI_OFF`).
- **Custom 12×11 GIF Player:** Upload any GIF or image from the web UI; the browser resizes and encodes it to `12 × 11` pixels (≤ 32 KB), saves it to ESP32 `LittleFS`, and plays it on demand.
- **Wireless OTA Updates:** Upload compiled `firmware.bin` directly from the web dashboard (`/api/ota`) or via PlatformIO (`ArduinoOTA` on port `3232`).

---

## Hardware Requirements

- **Microcontroller:** ESP32-C3 SuperMini
- **LED Matrix:** 132 × WS2812B / NeoPixel RGB LEDs arranged as **12 vertical strips of 11 LEDs** (`12 × 11` grid, `NEO_GRB + NEO_KHZ800`) wired in a **vertical serpentine** starting with `DIN` at top-left `I` `(0, 0)` and ending at top-right `A` `(11, 0)`
- **Buzzer (Optional):** Passive piezo or active 3.3V buzzer connected to `GPIO 5` (`BUZZER_PIN`) and `GND`
- **Power Supply:** External regulated **5V** power supply capable of powering 132 LEDs (shared `GND` with the ESP32-C3 SuperMini)
- *(Optional)* 330–470 Ω resistor on the LED data line and a 3.3V-to-5V logic level shifter (e.g. `74AHCT125`) for long data wires

### Pin Configuration

| Signal | Default GPIO | Notes |
| --- | --- | --- |
| LED Matrix `DIN` | `GPIO 6` (`LED_PIN`) | Configurable in `src/config.h`. Avoid flash pins (`12–17`), USB pins (`18–19`), and strapping/onboard pins (`2`, `8`, `9`). |
| Buzzer `+` / Signal | `GPIO 5` (`BUZZER_PIN`) | Configurable in `src/config.h`. Connect `-` to `GND`. Supports both Passive Piezo (melody) and Active Buzzer (beep) via web UI. |
| Power (`5V` / `GND`) | External 5V + Common `GND` | Do not power all 132 LEDs at high brightness directly from the SuperMini's 3.3V or USB trace. |

---

## Project Structure

```text
├── index.html                 # ESP Web Tools USB flasher & navigation hub (GitHub Pages entry)
├── manifest.json              # ESP Web Tools manifest referencing the 3 ESP32-C3 binaries
├── firmware/
│   ├── bootloader.bin         # Compiled bootloader (offset 0x0000 / 0)
│   ├── partitions.bin         # Compiled partition table (offset 0x8000 / 32768)
│   └── firmware.bin           # Compiled Word Clock firmware (offset 0x10000 / 65536)
├── web/
│   ├── index.html             # Standalone USB Web Controller dashboard (Chrome/Edge Web Serial)
│   └── manual.html            # Printable A4 User Manual with QR upload slots
├── platformio.ini             # PlatformIO config, USB CDC build flags, and library deps
└── src/
    ├── main.cpp               # Initialization and non-blocking main loop
    ├── config.h               # Pin, mDNS, serial, and optional default Wi-Fi configuration
    ├── config.h.example       # Clean template configuration file
    ├── ClockDisplayHAL.h/cpp  # NeoPixel HAL, brightness, word index table, 12x11 mapping
    ├── BuzzerController.h/cpp # Non-blocking passive/active buzzer alarm & hourly chime driver
    ├── NetworkManager.h/cpp   # Multi-Wi-Fi, fallback AP, mDNS, NVS, IP timezone, NTP
    ├── GifPlayer.h/cpp        # LittleFS storage, AnimatedGIF decoder, 12x11 scaling
    ├── WordClock.h/cpp        # Word logic, color modes, alarms, chimes, custom GIF mode
    ├── UsbWebController.h/cpp # USB Serial JSON protocol & shared command/status engine
    ├── EspWebServer.h/cpp     # Embedded HTTP WebServer (port 80) for http://<mdns>.local
    ├── WebPageHtml.h          # Embedded PROGMEM wireless dashboard HTML
    └── SerialHelper.h/cpp     # Conditional serial debug macros (USE_SERIAL)
```

---

## Build from Source (PlatformIO)

1. **Optional configuration (`src/config.h`):**
   Edit `src/config.h` (or copy `src/config.h.example` to `src/config.h`) to customize pins, mDNS hostname, or an optional fallback Wi-Fi:
   ```cpp
   #define USE_SERIAL 1
   #define LED_PIN 6
   #define BUZZER_PIN 5
   #define MDNS_HOSTNAME "wordclock"
   #define DEFAULT_WIFI_SSID ""
   #define DEFAULT_WIFI_PASSWORD ""
   ```

2. **Build, Upload & Monitor:**
   Using the PlatformIO VS Code extension or PlatformIO CLI:
   ```bash
   # Build firmware
   pio run --environment esp32-c3-devkitm-1

   # Upload via USB to ESP32-C3 SuperMini
   pio run --environment esp32-c3-devkitm-1 --target upload

   # Upload wirelessly via PlatformIO OTA (replace with clock IP or wordclock.local)
   pio run --environment esp32-c3-devkitm-1 --target upload --upload-port 192.168.x.x

   # Open Serial Monitor (115200 baud)
   pio device monitor --baud 115200
   ```

   If you rebuild firmware and want to update the browser flasher binaries, copy `bootloader.bin`, `partitions.bin`, and `firmware.bin` from `.pio/build/esp32-c3-devkitm-1/` into `firmware/`.

---

## LED Word Mapping (`ClockDisplayHAL`)

`ClockDisplayHAL` maps each word by `(row y, startX..endX)` on the `12 × 11` face (`132` LEDs total, wired as 12 vertical strips of 11 LEDs in serpentine order from `DIN` at top-left `I` `(0,0)` to top-right `A` `(11,0)`):

- **Prefix:** `IT` `(y=0, x=0..1)`, `IS` `(y=0, x=3..4)`
- **Minutes:** `FIFTEEN` `(y=1, x=2..8)`, `TWENTY` `(y=2, x=0..5)`, `FIVE` `(y=2, x=6..9)`, `TWENTYFIVE` `(y=2, x=0..9)`, `THIRTY` `(y=3, x=0..5)`, `TEN` `(y=3, x=7..9)`, `MINUTES` `(y=4, x=0..6)`, `PAST` `(y=5, x=0..3)`, `TO` `(y=5, x=3..4)`, `OCLOCK` `(y=10, x=6..11)`
- **Hours:** `HOUR_4` `(y=5, x=7..10)`, `HOUR_7` `(y=6, x=0..4)`, `HOUR_12` `(y=6, x=6..11)`, `HOUR_9` `(y=7, x=0..3)`, `HOUR_5` `(y=7, x=4..7)`, `HOUR_2` `(y=7, x=9..11)`, `HOUR_8` `(y=8, x=0..4)`, `HOUR_11` `(y=8, x=6..11)`, `HOUR_6` `(y=9, x=0..2)`, `HOUR_3` `(y=9, x=3..7)`, `HOUR_1` `(y=9, x=8..10)`, `HOUR_10` `(y=10, x=0..2)`

If your physical LED strip layout differs, update `WORDS_TO_LEDS[]` and `cartesianToWordClockLEDStripIndex()` in `src/ClockDisplayHAL.cpp`.

---

## Troubleshooting & Notes

- **Brightness / Power Brownouts:** Default brightness is `80` (configurable live from `0–255` in the Web Controller and saved to NVS). Keep brightness low (`<= 100`) if testing over USB, or power the 132-LED strip from an external 5V supply.
- **Web Serial / Flasher Port Busy:** Close the PlatformIO Serial Monitor before flashing in `index.html` or connecting in `web/index.html`.
- **Android `.local` Discovery:** Some Android devices do not resolve mDNS `.local` addresses; use the clock's IP address (`http://192.168.x.x`, shown in the USB controller or router) or the fallback hotspot (`WordClock` → `http://192.168.4.1`).
