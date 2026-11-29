# 🎄 Christmas Lights — Addressable LED Matrix Garland

Firmware for driving arbitrary-size addressable LED matrices (WS2812 / NeoPixel, up to 16×16 pixels) on Arduino-compatible microcontrollers using the **FastLED** library. Includes a collection of festive, procedural, and text-scrolling visual effects with non-blocking execution and automatic rotation.

---

## Features

- **Flexible Matrix Geometry:** Supports custom dimensions (e.g., `16×16`, `14×13`, `10×10`) up to 256 pixels.
- **Configurable Wiring Layout:** Supports both `ZIGZAG` (serpentine) and `PARALLEL` (progressive) strip layouts across all 8 corner/direction combinations (`kLbr`, `kLbu`, `kLtr`, `kLtd`, `kRtl`, `kRtd`, `kRbl`, `kRbu`).
- **Non-Blocking Architecture:** All animations and effect transitions run via non-blocking `millis()` timers without `delay()`.
- **Built-in Fonts:** Includes a 5×8 bitmap font (ASCII + Cyrillic CP1251 with automatic UTF-8 conversion) and a compact 3×5 digit font for clocks.
- **23 Visual Effects:** Procedural Perlin noise palettes, seasonal pixel art, physics-based particles, and scrolling greetings.

---

## Hardware & Dependencies

### Requirements
- **Microcontroller:** Arduino Uno / Nano / Pro Mini (ATmega328P), ESP8266, or ESP32.
- **LED Strip / Matrix:** WS2812 / WS2812B addressable RGB LEDs.
- **Libraries:**
  - [FastLED](https://github.com) (`>= 3.3.3`)
  - [RTClib](https://github.com) (optional, required for the `CLOCK` effect)

### Default Pinout & Power

| Parameter | Default Value | Description |
| :--- | :--- | :--- |
| `DATA_PIN` | `9` | GPIO connected to the LED matrix `DIN` line |
| `COLOR_ORDER` | `GRB` | RGB channel ordering for WS2812 LEDs |
| `BRIGHTNESS` | `50` | Global brightness limit (`0–255`) |

> **Power Note:** A 14×13 (182 LEDs) or 16×16 (256 LEDs) matrix can draw significant current on bright white frames. Use an external 5V power supply with a common ground to the microcontroller and a 330–470 Ω resistor on the data line.

---

## Project Structure

```text
├── include/
│   ├── LedMatrix.h       # Low-level 2D coordinate mapping, drawing primitives, and fonts
│   ├── EffectManager.h   # Effect state machine, scheduling, and animation declarations
│   └── Timer.h           # Non-blocking software interval timer
└── src/
    ├── LedMatrix.cpp     # Matrix driver and PROGMEM glyph tables implementation
    ├── EffectManager.cpp # Visual effects implementation
    ├── Timer.cpp         # Timer implementation
    └── main.cpp          # Application entry point and effect configuration
```

---

## Configuration

### 1. Matrix Dimensions & Wiring (`src/main.cpp`)
Configure the matrix size and physical data-in corner in `src/main.cpp`:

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
To override the default data pin or color order across all translation units in PlatformIO, add `build_flags` to `platformio.ini`:

```ini
build_flags =
  -DDATA_PIN=9
  -DCOLOR_ORDER=GRB
  -DBRIGHTNESS=50
```

### 3. Enabling / Disabling Effects (`src/main.cpp`)
All effects are enabled by default. Disable unwanted effects in `setup()`:

```cpp
effects.setEnabled(EffectManager::CLOCK, false);
effects.setEnabled(EffectManager::FLYING_BALL, false);
```

---

## Available Effects

| Category | Effect IDs | Description |
| :--- | :--- | :--- |
| **Festive & Pixel Art** | `CHRISTMAS_TREE`, `SNOWMAN`, `ICICLES` | Layered Christmas tree with blinking garland, animated winking snowman, and blue icicles with flashing white tips |
| **Weather & Nature** | `SNOWFALL`, `STARFALL`, `FIRE` | Snowflakes with gentle wind drift, diagonal fading comets, and procedural fire with rising embers |
| **Perlin Noise** | `CLOUD_NOISE`, `FOREST_NOISE`, `LAVA_NOISE`, `OCEAN_NOISE`, `PLASMA_NOISE`, `RAINBOW_NOISE`, `RAINBOW_STRIPE_NOISE` | Smooth 3D Perlin noise mapped to FastLED color palettes |
| **Geometric & Classic** | `FIREWORK`, `MATRIX`, `COLOR_FLASH`, `PIXEL_FILL`, `RAINBOW`, `RAINBOW_DIAGONAL` | Expanding firework rings, falling Matrix streams, confetti flashes, Fisher-Yates random pixel fill/clear, and rainbow gradients |
| **Physics & Utility** | `FLYING_BALL`, `FLYING_BALLS`, `RUNNING_BY_TEXT`, `RUNNING_EN_TEXT`, `CLOCK` | Bouncing balls with trails, smooth scrolling Cyrillic/ASCII text, and 3×5 digital clock |
