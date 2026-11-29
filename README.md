# 🎄 Christmas Lights — Addressable LED Matrix Garland

> Firmware for arbitrary-size addressable LED matrices (WS2812 / WS2812B) powered by Arduino and **FastLED**, featuring festive pixel-art scenes, procedural animations, scrolling greetings, and an optional DS3231 real-time clock.

---

## Features

- **Flexible Matrix Geometry:** Supports custom dimensions (e.g., `16×16`, `14×13`, `10×10`) up to 256 pixels.
- **Configurable Wiring Layout:** Supports both `ZIGZAG` (serpentine) and `PARALLEL` (progressive) strip layouts across all 8 corner/direction combinations (`kLbr`, `kLbu`, `kLtr`, `kLtd`, `kRtl`, `kRtd`, `kRbl`, `kRbu`).
- **Non-Blocking Execution:** All animations, smooth anti-aliased physics, and effect transitions run via non-blocking `millis()` timers without `delay()`.
- **Plug-and-Play RTC Support:** Automatically detects a **DS3231** module on the I2C bus (`0x68`) at startup and runtime—enables the `CLOCK` effect when connected and gracefully skips it if absent or disconnected.
- **Built-in Bitmap Fonts:** Includes a 5×8 glyph table (ASCII + Cyrillic CP1251 with automatic UTF-8 decoding) and a compact 3×5 digit font for the digital clock.
- **24 Visual Effects:** Festive pixel art, procedural 3D Perlin noise palettes, particle simulations, and scrolling text.

---

## Hardware & Wiring

### Requirements
- **Microcontroller:** Arduino Uno / Nano / Pro Mini (ATmega328P), ESP8266, or ESP32.
- **LED Strip / Matrix:** WS2812 / WS2812B addressable RGB LEDs.
- **Libraries:**
  - [FastLED](https://github.com) (`= 3.3.3`)
  - [RTClib](https://github.com) (optional, required for the `CLOCK` effect)
  - `Wire` (built-in Arduino I2C library)

### Target Board & Resource Footprint
Developed and tested on **Arduino Pro Mini (ATmega328P, 5V / 16 MHz)** (also compatible with Arduino Uno, Nano, ESP8266, and ESP32).

### Pinout (Arduino Pro Mini)

| Component Pin | Arduino Pro Mini Pin | Description |
| :--- | :--- | :--- |
| Matrix `DIN` | `D9` | LED strip data signal (connect via a 330–470 Ω resistor) |
| Matrix `5V` / `GND` | External `5V` / `GND` | Common ground with Arduino |
| DS3231 `SDA` | `A4` | I2C data line (optional) |
| DS3231 `SCL` | `A5` | I2C clock line (optional) |
| DS3231 `VCC` / `GND` | `5V` (or `3.3V`) / `GND` | RTC power supply |

> **Power Note:** A `14×13` (182 LEDs) or `16×16` (256 LEDs) matrix can draw significant current on bright frames. Always power the LED matrix from a dedicated 5V power supply with a common ground to the microcontroller.

---

## Project Structure

```text
├── include/
│   ├── LedMatrix.h       # 2D coordinate mapping, drawing primitives, and font declarations
│   ├── EffectManager.h   # Effect state machine, scheduling, RTC integration, and animations
│   └── Timer.h           # Non-blocking software interval timer
└── src/
    ├── LedMatrix.cpp     # Matrix driver and PROGMEM glyph tables
    ├── EffectManager.cpp # Visual effects implementation
    ├── Timer.cpp         # Timer implementation
    └── main.cpp          # Hardware setup, RTC auto-detection, and effect configuration
```

---

## Configuration

### 1. Matrix Dimensions & Wiring (`src/main.cpp`)
Set the matrix width, height, wiring corner, and rotation interval in `src/main.cpp`:

```cpp
constexpr uint8_t kMatrixWidth = 14;
constexpr uint8_t kMatrixHeight = 13;
constexpr uint32_t kEffectDurationSec = 20;

LedMatrix led_matrix(kMatrixWidth, kMatrixHeight, kRtd, ZIGZAG);
```

#### Connection Corner Codes

| Enum | Corner | Initial Strip Direction |
| :--- | :--- | :--- |
| `kLbr` | Left-Bottom | Right |
| `kLbu` | Left-Bottom | Up |
| `kLtr` | Left-Top | Right |
| `kLtd` | Left-Top | Down |
| `kRbl` | Right-Bottom | Left |
| `kRbu` | Right-Bottom | Up |
| `kRtl` | Right-Top | Left |
| `kRtd` | Right-Top | Down |

### 2. Hardware Macros (`platformio.ini` or `LedMatrix.h`)
To override the default data pin, RGB channel order, or brightness across all compilation units in PlatformIO, add `build_flags` to `platformio.ini`:

```ini
build_flags =
  -DDATA_PIN=9
  -DCOLOR_ORDER=GRB
  -DBRIGHTNESS=50
```

### 3. Enabling / Disabling Effects (`src/main.cpp`)
All effects are enabled by default (`CLOCK` is managed automatically based on RTC detection). Disable any unwanted effects in `setup()`:

```cpp
effects.setEnabled(EffectManager::FLYING_BALLS, false);
```

---

## Available Effects

| Category | Effect IDs | Description |
| :--- | :--- | :--- |
| **Festive & Pixel Art** | `CHRISTMAS_TREE`, `SNOWMAN`, `ICICLES` | Layered Christmas tree with blinking garland and pulsing star, animated winking snowman with waving arm, and deep-blue icicles with flashing white tips |
| **Weather & Nature** | `SNOWFALL`, `STARFALL`, `FIRE` | Snowflakes with gentle wind drift, diagonal fading comets, and procedural fire with rising embers |
| **Perlin Noise** | `CLOUD_NOISE`, `FOREST_NOISE`, `LAVA_NOISE`, `OCEAN_NOISE`, `PLASMA_NOISE`, `RAINBOW_NOISE`, `RAINBOW_STRIPE_NOISE` | Smooth 3D Perlin noise mapped to FastLED color palettes |
| **Geometric & Classic** | `FIREWORK`, `MATRIX`, `COLOR_FLASH`, `PIXEL_FILL`, `RAINBOW`, `RAINBOW_DIAGONAL` | Expanding firework rings, falling Matrix code streams, confetti flashes, Fisher-Yates random pixel fill/clear, and rainbow gradients |
| **Physics & Utility** | `FLYING_BALL`, `FLYING_BALLS`, `RUNNING_BY_TEXT`, `RUNNING_EN_TEXT`, `CLOCK` | Sub-pixel anti-aliased bouncing ball, multi-ball trails, smooth scrolling Cyrillic/ASCII greetings, and 3×5 digital clock (`HH:MM:SS`) |
