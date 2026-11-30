#ifndef EFFECT_MANAGER_H
#define EFFECT_MANAGER_H

#include <Arduino.h>
#include <LedMatrix.h>
#include <RTClib.h>
#include <Timer.h>
#include <Wire.h>

/// @brief Fire brightness attenuation mask stored in program memory
extern const uint8_t kValueMask[8][16] PROGMEM;

/// @brief Fire hue offset mask stored in program memory
extern const uint8_t kHueMask[8][16] PROGMEM;

/// @brief Manages lifecycle, timing, and rendering of LED matrix visual effects
class EffectManager {
public:
  /// @brief Identifiers for available visual effects
  enum EffectID : uint8_t {
    FIREWORK,
    CHRISTMAS_TREE,
    SNOWMAN,
    PIXEL_FILL,
    ICICLES,
    CLOUD_NOISE,
    FOREST_NOISE,
    LAVA_NOISE,
    OCEAN_NOISE,
    PLASMA_NOISE,
    RAINBOW_NOISE,
    RAINBOW_STRIPE_NOISE,
    COLOR_FLASH,
    SNOWFALL,
    RAINBOW,
    RAINBOW_DIAGONAL,
    MATRIX,
    RUNNING_BY_TEXT,
    RUNNING_EN_TEXT,
    CLOCK,
    STARFALL,
    FIRE,
    FLYING_BALL,
    FLYING_BALLS,
    COUNT
  };

private:
  static constexpr uint8_t kLetterWidth = 5;
  static constexpr uint16_t kMaxPixels = 256;
  static constexpr uint8_t kMaxMatrixWidth = 16;
  static constexpr uint8_t kMaxGarlandLights = 14;
  static constexpr uint8_t kBallsAmount = 3;
  static constexpr uint8_t kRtcI2cAddress = 0x68;
  static constexpr unsigned long kDefaultSpeedTimerInterval = 70;

  struct GarlandLight {
    uint8_t x;
    uint8_t y;
    uint8_t hue;
    uint8_t brightness;
  };

  LedMatrix &led_matrix_;
  Timer switch_timer_;
  Timer speed_timer_;
  uint8_t current_effect_ = 0;
  uint32_t enabled_mask_ = 0;
  bool speed_timer_changed_ = false;

  // Shared rainbow hue state
  uint8_t ihue_ = 0;

  // Firework state
  uint8_t fw_x_ = 0;
  uint8_t fw_y_ = 0;
  uint8_t fw_radius_ = 0;
  uint8_t fw_max_radius_ = 0;
  uint8_t fw_hue_ = 0;
  bool fw_active_ = false;

  // Running text state
  int16_t text_offset_ = 0;
  bool text_initialized_ = false;

  // Fire state
  uint8_t fire_matrix_[8][16] = {};
  uint8_t fire_line_[16] = {};
  uint8_t fire_pcnt_ = 100;

  // Single flying ball state (fixed-point x10 coordinates)
  int16_t ball_coord_[2] = {};
  int8_t ball_vector_[2] = {};
  CRGB ball_color_ = CRGB::White;
  bool ball_initialized_ = false;

  // Multiple flying balls state (fixed-point x10 coordinates)
  int16_t balls_coord_[kBallsAmount][2] = {};
  int8_t balls_vector_[kBallsAmount][2] = {};
  CRGB balls_colors_[kBallsAmount] = {};
  bool balls_initialized_ = false;

  // Pixel fill state
  uint8_t pixel_order_[kMaxPixels] = {};
  uint16_t pixel_fill_step_ = 0;
  bool pixel_filling_ = true;
  bool pixel_order_initialized_ = false;

  // Christmas tree state
  GarlandLight garland_[kMaxGarlandLights] = {};
  bool tree_initialized_ = false;

  // Icicles state
  uint8_t icicle_lengths_[kMaxMatrixWidth] = {};
  uint8_t icicle_glint_[kMaxMatrixWidth] = {};
  bool icicles_initialized_ = false;

  // Snowman state
  uint8_t snowman_tick_ = 0;

  // Clock state
  RTC_DS3231 *rtc_ = nullptr;
  CRGB clock_color_ = CRGB::Cyan;
  uint8_t clock_last_sec_ = 255;

  /// @brief Check if the RTC module responds on the I2C bus
  /// @return true if the device acknowledged address 0x68
  bool isRtcConnected() const;

  /// @brief Render digital clock (HH:MM:SS) using 3x5 font
  /// @param color Foreground digit color
  void effectClock();

  /// @brief Find the next enabled effect ID starting after a given index
  /// @param from Current effect index
  /// @return Next enabled effect index, or `from` if none are enabled
  uint8_t nextEnabledEffect(uint8_t from) const;

  /// @brief Reset internal state flags for all stateful effects
  void resetEffectStates();

  /// @brief Dispatch execution to the specified effect handler
  /// @param id Effect identifier
  void runEffect(uint8_t id);

  /// @brief Render expanding firework circles
  void effectFirework();

  /// @brief Render 3D Perlin noise using a given palette
  /// @param color_palette FastLED 16-color palette
  /// @param noise_scale Spatial zoom factor
  /// @param color_loop Non-zero value enables continuous hue rotation
  void effectNoise(const CRGBPalette16 &color_palette, uint16_t noise_scale,
                   uint8_t color_loop);

  /// @brief Render random colored confetti flashes with smooth fading
  void effectColorFlash();

  /// @brief Render falling snowflakes with optional horizontal wind drift
  /// @param snow_dense Spawn inverse probability (1 in snow_dense)
  /// @param wind_chance Horizontal drift probability in percent (0-100)
  void effectSnowfall(uint8_t snow_dense = 10, uint8_t wind_chance = 20);

  /// @brief Render horizontal scrolling rainbow gradient
  void effectRainbow();

  /// @brief Render diagonal scrolling rainbow gradient
  void effectRainbowDiagonal();

  /// @brief Render falling green Matrix code streams
  /// @param spawn_chance New stream inverse probability (1 in spawn_chance)
  /// @param tail_fade Tail brightness decay step
  void effectMatrix(uint8_t spawn_chance = 16, uint8_t tail_fade = 35);

  /// @brief Render non-blocking horizontally scrolling text
  /// @param text Null-terminated string (ASCII or CP1251)
  /// @param color Mode 1 (offset hue), Mode 2 (index hue), or 24-bit RGB color
  void effectRunningText(const char *text, uint32_t color);

  /// @brief Render diagonal falling comets with fading tails
  /// @param tail_step Tail fade rate (0-255)
  /// @param saturation Comet color saturation (0-255)
  /// @param star_dense Spawn inverse probability (1 in star_dense)
  void effectStarfall(uint8_t tail_step = 100, uint8_t saturation = 200,
                      uint8_t star_dense = 60);

  /// @brief Render interpolated procedural fire with optional sparks
  /// @param hue_add Hue shift applied to the flame palette (0-230)
  /// @param sparkles Enable flying embers above the flame
  void effectFire(uint8_t hue_add = 0, bool sparkles = true);

  /// @brief Render a single bouncing square ball
  /// @param is_random_color Change color on wall collision
  /// @param ball_size Side length of the ball in pixels
  void effectFlyingBall(bool is_random_color = true, uint8_t ball_size = 3);

  /// @brief Render multiple bouncing 1-pixel balls with optional trails
  /// @param ball_track Enable fading motion trails
  /// @param track_step Trail decay step (higher value = shorter trail)
  void effectFlyingBalls(bool ball_track = true, uint8_t track_step = 70);

  /// @brief Randomize pixel order using Fisher-Yates shuffle
  void shufflePixelOrder();

  /// @brief Render sequential random pixel fill followed by pixel clear
  void effectPixelFill();

  /// @brief Generate random icicle lengths and reset tip glints
  void initIcicles();

  /// @brief Render blue icicles at the top edge with blinking white tips
  void effectIcicles();

  /// @brief Initialize Christmas tree garland bulb positions
  void initChristmasTree();

  /// @brief Render a centered Christmas tree with blinking garland lights
  void effectChristmasTree();

  /// @brief Render an animated snowman with winking eye and waving arm
  void effectSnowman();

  /// @brief Chane effect speed timer interval
  void changeSpeedTimer(unsigned long interval);

public:
  /// @brief Construct a new EffectManager object
  /// @param matrix Reference to the LedMatrix controller
  /// @param effect_duration_s Duration of each effect in seconds
  EffectManager(LedMatrix &matrix, uint32_t effect_duration_s);

  /// @brief Enable or disable a specific effect in the rotation list
  /// @param id Effect identifier
  /// @param enabled true to enable, false to disable
  void setEnabled(EffectID id, bool enabled);

  /// @brief Check if an effect is enabled
  /// @param id Effect identifier
  /// @return true if enabled
  bool isEnabled(EffectID id) const;

  /// @brief Check if an effect is enabled by numeric index
  /// @param idx Numeric effect index
  /// @return true if enabled
  bool isEnabled(uint8_t idx) const;

  /// @brief Attach an external DS3231 RTC module for the CLOCK effect
  /// @param rtc Pointer to an initialized RTC_DS3231 instance
  /// @param color Foreground color for clock digits
  void attachRTC(RTC_DS3231 *rtc, CRGB color = CRGB::Cyan);

  /// @brief Advance active effect frame and switch effects on timer expiration
  void run();
};

#endif
