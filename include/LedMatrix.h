#ifndef LED_MATRIX_H
#define LED_MATRIX_H

#include <Arduino.h>
#include <FastLED.h> // Requires FastLED 3.3.3

/// @brief GPIO pin connected to the LED strip data line
#ifndef DATA_PIN
#define DATA_PIN 9
#endif

/// @brief RGB channel ordering for the LED strip
#ifndef COLOR_ORDER
#define COLOR_ORDER GRB
#endif

/// @brief Default global brightness (0-255)
#ifndef BRIGHTNESS
#define BRIGHTNESS 50
#endif

/// @brief Corner of the data input and wiring direction
enum LedMatrixConnection : uint8_t {
  kLbu, ///< Left-bottom corner, vertical (up)
  kLbr, ///< Left-bottom corner, horizontal (right)
  kRbu, ///< Right-bottom corner, vertical (up)
  kRbl, ///< Right-bottom corner, horizontal (left)
  kLtr, ///< Left-top corner, horizontal (right)
  kLtd, ///< Left-top corner, vertical (down)
  kRtl, ///< Right-top corner, horizontal (left)
  kRtd  ///< Right-top corner, vertical (down)
};

/// @brief Physical strip layout across rows or columns
enum MatrixType : uint8_t {
  ZIGZAG,  ///< Alternating row/column direction (serpentine)
  PARALLEL ///< Same direction for every row/column (progressive)
};

/// @brief 5x8 font bitmap table stored in program memory (ASCII + CP1251)
extern const uint8_t kFontHEX[][5] PROGMEM;

/// @brief 3x5 digit font bitmap table stored in program memory (0-9)
extern const uint8_t kFont3x5[][3] PROGMEM;

/// @brief Driver and 2D graphics helper for addressable LED matrices
class LedMatrix {
private:
  static constexpr uint8_t kLetterWidth = 5;
  static constexpr uint8_t kLetterHeight = 8;
  static constexpr uint8_t kDigitWidth = 3;
  static constexpr uint8_t kDigitHeight = 5;
  static constexpr uint8_t kFadeThreshold = 30;

  uint8_t width_;
  uint8_t height_;
  LedMatrixConnection connection_;
  MatrixType type_;

  uint16_t pixels_count_;
  CRGB *leds_;

  // Perlin noise state
  uint16_t noise_x_ = 0;
  uint16_t noise_y_ = 0;
  uint16_t noise_z_ = 0;
  uint16_t noise_speed_ = 20;
  uint8_t ihue_ = 0;
  uint8_t *noise_;

  // Text rendering state
  uint8_t text_height_ = 2;          ///< Vertical offset from the bottom edge
  bool text_direction_ = true;       ///< true = horizontal, false = vertical
  bool mirror_horizontally_ = false; ///< Mirror glyphs horizontally
  bool mirror_vertically_ = false;   ///< Mirror glyphs vertically

public:
  /// @brief Construct a new LedMatrix object
  /// @param width Matrix width in pixels
  /// @param height Matrix height in pixels
  /// @param connection Data input corner and initial direction
  /// @param type Strip wiring layout (ZIGZAG or PARALLEL)
  LedMatrix(uint8_t width, uint8_t height, LedMatrixConnection connection,
            MatrixType type = ZIGZAG);

  /// @brief Release allocated pixel and noise buffers
  ~LedMatrix();

  LedMatrix(const LedMatrix &) = delete;
  LedMatrix &operator=(const LedMatrix &) = delete;

  /// @brief Get matrix width in pixels
  /// @return Matrix width
  uint8_t width() const;

  /// @brief Get matrix height in pixels
  /// @return Matrix height
  uint8_t height() const;

  /// @brief Get total number of pixels
  /// @return Product of width and height
  uint16_t pixels_count() const;

  /// @brief Initialize FastLED controller, set brightness, and clear display
  /// @note Uses DATA_PIN, COLOR_ORDER, and BRIGHTNESS macros
  void setup();

  /// @brief Set all pixels to black in the buffer
  /// @note Does not update physical LEDs; call FastLED.show() afterwards
  void clear();

  /// @brief Map 2D coordinates to a 1D strip index
  /// @param x Horizontal coordinate (0 to width - 1)
  /// @param y Vertical coordinate (0 to height - 1)
  /// @return Linear index (0 to pixels_count - 1), or pixels_count if out of
  /// bounds
  uint16_t getPixelIndex(uint8_t x, uint8_t y) const;

  /// @brief Set pixel color at 2D coordinates
  /// @param x Horizontal coordinate (0 to width - 1)
  /// @param y Vertical coordinate (0 to height - 1)
  /// @param color Target CRGB color
  void setPixelColor(uint8_t x, uint8_t y, CRGB color);

  /// @brief Set pixel color by linear index
  /// @param idx Linear pixel index (0 to pixels_count - 1)
  /// @param color Target CRGB color
  void setPixelColor(uint16_t idx, CRGB color);

  /// @brief Read pixel color at 2D coordinates
  /// @param x Horizontal coordinate (0 to width - 1)
  /// @param y Vertical coordinate (0 to height - 1)
  /// @return Current CRGB color, or CRGB::Black if out of bounds
  CRGB getPixelColor(uint8_t x, uint8_t y) const;

  /// @brief Read pixel color by linear index
  /// @param idx Linear pixel index (0 to pixels_count - 1)
  /// @return Current CRGB color, or CRGB::Black if out of bounds
  CRGB getPixelColor(uint16_t idx) const;

  /// @brief Read one column byte of a character glyph from program memory
  /// @param font Character code (ASCII 0x20-0x7E or CP1251 0xC0-0xFF)
  /// @param row Glyph column index (0 to 4)
  /// @return 8-bit column bitmap, or 0 if out of range
  uint8_t getLetter(uint8_t font, uint8_t row) const;

  /// @brief Draw a circle outline using the midpoint algorithm
  /// @param x0 Center X coordinate
  /// @param y0 Center Y coordinate
  /// @param r Circle radius in pixels
  /// @param c Outline CRGB color
  void drawCircle(uint8_t x0, uint8_t y0, uint8_t r, CRGB c);

  /// @brief Render one frame of 3D Perlin noise mapped to a color palette
  /// @param color_palette FastLED 16-entry color palette
  /// @param noise_scale Spatial zoom factor for noise coordinates
  /// @param color_loop Non-zero value enables continuous hue rotation
  void drawNoise(const CRGBPalette16 &color_palette, uint16_t noise_scale,
                 uint8_t color_loop);

  /// @brief Set Perlin noise animation speed and temporal smoothing
  /// @param speed Step increment along the Z axis (values < 50 enable
  /// smoothing)
  void setNoiseSpeed(uint16_t speed) { noise_speed_ = speed; }

  /// @brief Draw a single decimal digit (0-9) using the 3x5 font
  /// @param digit Digit value (0 to 9)
  /// @param x Bottom-left X coordinate
  /// @param y Bottom-left Y coordinate
  /// @param color Foreground CRGB color
  void drawDigit3x5(uint8_t digit, uint8_t x, uint8_t y, CRGB color);

  /// @brief Draw a character glyph with clipping and scroll offset support
  /// @param index Character position in the string (used for rainbow mode 2)
  /// @param letter Character code (ASCII or CP1251)
  /// @param offset Scroll position (X in horizontal mode, Y in vertical mode)
  /// @param color Mode 1 (offset hue), Mode 2 (index hue), or 24-bit RGB color
  void drawLetter(uint8_t index, uint8_t letter, int16_t offset,
                  uint32_t color);

  /// @brief Dim all pixels toward black by a given step
  /// @param step Subtraction factor (0-255)
  /// @note Pixels with all channels below kFadeThreshold are set to black
  void fade(uint8_t step);

  /// @brief Dim a single pixel toward black by a given step
  /// @param x Horizontal coordinate (0 to width - 1)
  /// @param y Vertical coordinate (0 to height - 1)
  /// @param step Subtraction factor (0-255)
  void fadePixel(uint8_t x, uint8_t y, uint8_t step);

  /// @brief Set vertical baseline offset for text rendering
  /// @param h Offset in pixels from the bottom edge
  void setTextHeight(uint8_t h) { text_height_ = h; }

  /// @brief Set text scroll orientation
  /// @param horizontal true for horizontal scroll, false for vertical scroll
  void setTextDirection(bool horizontal) { text_direction_ = horizontal; }

  /// @brief Enable or disable horizontal glyph mirroring
  /// @param mirror true to mirror horizontally
  void setMirrorHorizontally(bool mirror) { mirror_horizontally_ = mirror; }

  /// @brief Enable or disable vertical glyph mirroring
  /// @param mirror true to mirror vertically
  void setMirrorVertically(bool mirror) { mirror_vertically_ = mirror; }
};

#endif