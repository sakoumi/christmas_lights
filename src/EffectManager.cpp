#include <EffectManager.h>

EffectManager::EffectManager(LedMatrix &matrix, uint32_t effect_duration_s)
    : led_matrix_(matrix), switch_timer_(effect_duration_s * 1000UL),
      speed_timer_(kDefaultSpeedTimerInterval) {
  enabled_mask_ = (COUNT >= 32) ? 0xFFFFFFFFUL : ((1UL << COUNT) - 1);
  randomSeed(analogRead(0) + analogRead(1));
}

uint8_t EffectManager::nextEnabledEffect(uint8_t from) const {
  for (uint8_t i = 1; i <= COUNT; i++) {
    uint8_t idx = (from + i) % COUNT;
    if (enabled_mask_ & (1UL << idx)) {
      return idx;
    }
  }
  return from;
}

void EffectManager::setEnabled(EffectID id, bool enabled) {
  if (id >= COUNT) {
    return;
  }
  if (enabled) {
    enabled_mask_ |= (1UL << id);
  } else {
    enabled_mask_ &= ~(1UL << id);
  }
}

bool EffectManager::isEnabled(EffectID id) const {
  return (id < COUNT) && (enabled_mask_ & (1UL << id));
}

bool EffectManager::isEnabled(uint8_t idx) const {
  return (idx < COUNT) && (enabled_mask_ & (1UL << idx));
}

void EffectManager::resetEffectStates() {
  fw_active_ = false;
  text_initialized_ = false;
  fire_pcnt_ = 100;
  ball_initialized_ = false;
  balls_initialized_ = false;
  pixel_order_initialized_ = false;
  tree_initialized_ = false;
  icicles_initialized_ = false;
  snowman_tick_ = 0;
  clock_last_sec_ = 255;

  speed_timer_changed_ = false;
  speed_timer_.setInterval(kDefaultSpeedTimerInterval);
}

void EffectManager::run() {
  if (enabled_mask_ == 0) {
    return;
  }

  // Switch immediately if the active effect was disabled at runtime
  if (!isEnabled(current_effect_)) {
    current_effect_ = nextEnabledEffect(current_effect_);
    resetEffectStates();
    switch_timer_.reset();
    led_matrix_.clear();
    FastLED.show();
  }

  runEffect(current_effect_);

  if (switch_timer_.isTick()) {
    uint8_t next_effect = nextEnabledEffect(current_effect_);
    switch_timer_.reset();

    // Clear buffer only when transitioning to a different effect
    if (next_effect != current_effect_) {
      current_effect_ = next_effect;
      resetEffectStates();
      led_matrix_.clear();
      FastLED.show();
    }
  }
}

void EffectManager::runEffect(uint8_t id) {
  switch (id) {
  case FIREWORK:
    effectFirework();
    break;
  case CHRISTMAS_TREE:
    effectChristmasTree();
    break;
  case SNOWMAN:
    effectSnowman();
    break;
  case PIXEL_FILL:
    effectPixelFill();
    break;
  case ICICLES:
    effectIcicles();
    break;
  case CLOUD_NOISE:
    effectNoise(CloudColors_p, 30, 0);
    break;
  case FOREST_NOISE:
    effectNoise(ForestColors_p, 120, 0);
    break;
  case LAVA_NOISE:
    effectNoise(LavaColors_p, 50, 0);
    break;
  case OCEAN_NOISE:
    effectNoise(OceanColors_p, 90, 0);
    break;
  case PLASMA_NOISE:
    effectNoise(PartyColors_p, 30, 1);
    break;
  case RAINBOW_NOISE:
    effectNoise(RainbowColors_p, 30, 1);
    break;
  case RAINBOW_STRIPE_NOISE:
    effectNoise(RainbowStripeColors_p, 20, 1);
    break;
  case COLOR_FLASH:
    effectColorFlash();
    break;
  case SNOWFALL:
    effectSnowfall();
    break;
  case RAINBOW:
    effectRainbow();
    break;
  case RAINBOW_DIAGONAL:
    effectRainbowDiagonal();
    break;
  case MATRIX:
    effectMatrix();
    break;
  case RUNNING_BY_TEXT:
    effectRunningText("З НОВЫМ ГОДАМ!", 1);
    break;
  case RUNNING_EN_TEXT:
    effectRunningText("HAPPY NEW YEAR!", 2);
    break;
  case STARFALL:
    effectStarfall();
    break;
  case FIRE:
    effectFire(0, true);
    break;
  case FLYING_BALL:
    effectFlyingBall(true, 3);
    break;
  case FLYING_BALLS:
    effectFlyingBalls(true, 70);
    break;
  case CLOCK:
    effectClock();
    break;
  default:
    break;
  }
}

void EffectManager::effectFirework() {
  if (!speed_timer_.isTick()) {
    return;
  }

  if (!speed_timer_changed_) {
    changeSpeedTimer(100);
  }

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h == 0) {
    return;
  }

  // Launch a new firework burst when previous one finishes
  if (!fw_active_) {
    fw_x_ = random8(w);
    fw_y_ = random8(h);

    float d_tl = sqrtf(sq(fw_x_) + sq(h - fw_y_));
    float d_bl = sqrtf(sq(fw_x_) + sq(fw_y_));
    float d_tr = sqrtf(sq(w - fw_x_) + sq(h - fw_y_));
    float d_br = sqrtf(sq(w - fw_x_) + sq(fw_y_));

    fw_max_radius_ =
        static_cast<uint8_t>(max(max(d_tl, d_bl), max(d_tr, d_br)));
    fw_radius_ = 1;
    fw_hue_ = random8();
    fw_active_ = true;
  }

  led_matrix_.clear();
  uint8_t hue = fw_hue_ + static_cast<uint8_t>(
                              fw_radius_ * (255.0f / static_cast<float>(w)));
  led_matrix_.drawCircle(fw_x_, fw_y_, fw_radius_, CHSV(hue, 255, 255));
  FastLED.show();

  fw_hue_ += 3;
  fw_radius_++;
  if (fw_radius_ >= fw_max_radius_) {
    fw_active_ = false;
  }
}

void EffectManager::effectNoise(const CRGBPalette16 &color_palette,
                                uint16_t noise_scale, uint8_t color_loop) {
  if (speed_timer_.isTick()) {
    led_matrix_.drawNoise(color_palette, noise_scale, color_loop);
    FastLED.show();
  }
}

void EffectManager::effectColorFlash() {
  if (!speed_timer_.isTick()) {
    return;
  }

  uint16_t count = led_matrix_.pixels_count();
  if (count == 0) {
    return;
  }

  for (uint8_t i = 0; i < 3; i++) {
    uint16_t idx = random(0, count);
    if (!led_matrix_.getPixelColor(idx)) {
      led_matrix_.setPixelColor(idx, CHSV(random8(), 255, 255));
    }
  }

  led_matrix_.fade(70);
  FastLED.show();
}

void EffectManager::effectSnowfall(uint8_t snow_dense, uint8_t wind_chance) {
  if (!speed_timer_.isTick()) {
    return;
  }

  if (!speed_timer_changed_) {
    changeSpeedTimer(110);
  }

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h < 2 || snow_dense == 0) {
    return;
  }

  const uint8_t top_y = h - 1;

  // Shift existing snowflakes down with optional horizontal drift
  for (uint8_t y = 0; y < top_y; y++) {
    for (uint8_t x = 0; x < w; x++) {
      CRGB above = led_matrix_.getPixelColor(x, y + 1);
      led_matrix_.setPixelColor(x, y, CRGB::Black);

      if (above) {
        int8_t target_x = x;

        if (wind_chance > 0 && random(0, 100) < wind_chance) {
          int8_t shift = (random(0, 2) == 0) ? -1 : 1;
          int8_t candidate_x = x + shift;

          if (candidate_x >= 0 && candidate_x < w &&
              !led_matrix_.getPixelColor(candidate_x, y) &&
              !led_matrix_.getPixelColor(candidate_x, y + 1)) {
            target_x = candidate_x;
          }
        }

        led_matrix_.setPixelColor(target_x, y, above);
      }
    }
  }

  // Spawn new snowflakes along the top row
  for (uint8_t x = 0; x < w; x++) {
    bool below_empty = !led_matrix_.getPixelColor(x, top_y - 1);
    bool left_empty = (x == 0) || !led_matrix_.getPixelColor(x - 1, top_y);

    if (below_empty && left_empty && (random(0, snow_dense) == 0)) {
      CRGB flake_color = CRGB(0xE0, 0xFF, 0xFF);
      flake_color.nscale8(random(165, 255));
      led_matrix_.setPixelColor(x, top_y, flake_color);
    } else {
      led_matrix_.setPixelColor(x, top_y, CRGB::Black);
    }
  }

  FastLED.show();
}

void EffectManager::effectRainbow() {
  if (!speed_timer_.isTick()) {
    return;
  }

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h == 0) {
    return;
  }

  ihue_ += 3;
  float step = 255.0f / static_cast<float>(w);

  for (uint8_t x = 0; x < w; x++) {
    uint8_t hue = ihue_ + static_cast<uint8_t>(x * step);
    CRGB color = CHSV(hue, 255, 255);
    for (uint8_t y = 0; y < h; y++) {
      led_matrix_.setPixelColor(x, y, color);
    }
  }

  FastLED.show();
}

void EffectManager::effectRainbowDiagonal() {
  if (!speed_timer_.isTick()) {
    return;
  }

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h == 0) {
    return;
  }

  ihue_ += 3;
  float aspect = static_cast<float>(w) / static_cast<float>(h);
  float scale = 255.0f / static_cast<float>(max(w, h));

  for (uint8_t x = 0; x < w; x++) {
    for (uint8_t y = 0; y < h; y++) {
      uint8_t hue = ihue_ + static_cast<uint8_t>((aspect * x + y) * scale);
      led_matrix_.setPixelColor(x, y, CHSV(hue, 255, 255));
    }
  }

  FastLED.show();
}

void EffectManager::effectMatrix(uint8_t spawn_chance, uint8_t tail_fade) {
  if (!speed_timer_.isTick()) {
    return;
  }

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h < 2 || spawn_chance == 0) {
    return;
  }

  const uint8_t top_y = h - 1;

  // Shift all columns down by one pixel
  for (uint8_t x = 0; x < w; x++) {
    for (uint8_t y = 0; y < top_y; y++) {
      led_matrix_.setPixelColor(x, y, led_matrix_.getPixelColor(x, y + 1));
    }
  }

  // Update top row: spawn bright heads or fade green tails
  for (uint8_t x = 0; x < w; x++) {
    CRGB top_pixel = led_matrix_.getPixelColor(x, top_y);

    if (!top_pixel) {
      if (random(0, spawn_chance) == 0) {
        led_matrix_.setPixelColor(x, top_y, CRGB(170, 255, 170));
      }
    } else if (top_pixel.r > 0) {
      led_matrix_.setPixelColor(x, top_y, CRGB(0, 255, 0));
    } else {
      uint8_t fade_step = tail_fade + random(0, tail_fade / 2);
      if (top_pixel.g > fade_step + 15) {
        top_pixel.g -= fade_step;
        led_matrix_.setPixelColor(x, top_y, top_pixel);
      } else {
        led_matrix_.setPixelColor(x, top_y, CRGB::Black);
      }
    }
  }
  FastLED.show();
}

void EffectManager::effectRunningText(const char *text, uint32_t color) {
  if (!speed_timer_.isTick() || text == nullptr) {
    return;
  }

  if (!speed_timer_changed_) {
    changeSpeedTimer(120);
  }

  const uint8_t w = led_matrix_.width();
  if (!text_initialized_) {
    text_offset_ = w;
    text_initialized_ = true;
  }
  FastLED.clear();
  uint16_t byte_idx = 0;
  uint8_t char_idx = 0;
  while (text[byte_idx] != '\0') {
    uint8_t ch = static_cast<uint8_t>(text[byte_idx]);
    // Skip UTF-8 lead bytes if passed; single-byte CP1251/ASCII renders
    // directly
    if (ch == 0xD0 || ch == 0xD1) {
      byte_idx++;
      continue;
    }
    led_matrix_.drawLetter(char_idx, ch,
                           text_offset_ + char_idx * (kLetterWidth + 1), color);
    byte_idx++;
    char_idx++;
  }
  text_offset_--;
  int16_t min_offset = -static_cast<int16_t>(char_idx) * (kLetterWidth + 1);
  if (text_offset_ < min_offset) {
    text_offset_ = w + 3;
  }
  FastLED.show();
}

void EffectManager::effectStarfall(uint8_t tail_step, uint8_t saturation,
                                   uint8_t star_dense) {
  if (!speed_timer_.isTick()) {
    return;
  }
  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w < 2 || h < 2 || star_dense == 0) {
    return;
  }
  const uint8_t top_y = h - 1;
  // Spawn comets along upper-left vertical edge (excluding top-left corner)
  for (uint8_t y = h / 2; y < top_y; y++) {
    bool is_empty = !led_matrix_.getPixelColor(0, y) &&
                    !led_matrix_.getPixelColor(0, y - 1) &&
                    !led_matrix_.getPixelColor(0, y + 1);
    if (is_empty && (random(0, star_dense) == 0)) {
      led_matrix_.setPixelColor(0, y, CHSV(random(0, 200), saturation, 255));
    }
  }
  // Spawn comets along left-top horizontal edge (including top-left corner)
  for (uint8_t x = 0; x < w / 2; x++) {
    CRGB prev_neighbor = (x == 0) ? led_matrix_.getPixelColor(0, top_y - 1)
                                  : led_matrix_.getPixelColor(x - 1, top_y);
    bool is_empty = !led_matrix_.getPixelColor(x, top_y) && !prev_neighbor &&
                    !led_matrix_.getPixelColor(x + 1, top_y);
    if (is_empty && (random(0, star_dense) == 0)) {
      led_matrix_.setPixelColor(x, top_y,
                                CHSV(random(0, 200), saturation, 255));
    }
  }
  // Shift all pixels diagonally down-right
  for (uint8_t y = 0; y < top_y; y++) {
    for (uint8_t x = w - 1; x > 0; x--) {
      led_matrix_.setPixelColor(x, y, led_matrix_.getPixelColor(x - 1, y + 1));
    }
  }
  // Fade border pixels to form comet tails
  for (uint8_t y = h / 2; y < top_y; y++) {
    led_matrix_.fadePixel(0, y, tail_step);
  }
  for (uint8_t x = 0; x < w / 2; x++) {
    led_matrix_.fadePixel(x, top_y, tail_step);
  }
  FastLED.show();
}

void EffectManager::effectFire(uint8_t hue_add, bool sparkles) {
  if (!speed_timer_.isTick()) {
    return;
  }

  if (!speed_timer_changed_) {
    changeSpeedTimer(100);
  }

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h == 0) {
    return;
  }
  // Shift fire heat buffer upward and generate a new bottom seed row
  if (fire_pcnt_ >= 100) {
    const uint8_t max_fire_y = (h < 8) ? h : 8;
    for (uint8_t y = max_fire_y - 1; y > 0; y--) {
      for (uint8_t x = 0; x < w; x++) {
        uint8_t mask_x = x & 0x0F;
        fire_matrix_[y][mask_x] = fire_matrix_[y - 1][mask_x];
      }
    }
    for (uint8_t x = 0; x < w; x++) {
      uint8_t mask_x = x & 0x0F;
      fire_matrix_[0][mask_x] = fire_line_[mask_x];
      fire_line_[mask_x] = random(64, 255);
    }
    fire_pcnt_ = 0;
  }
  // Render interpolated flame rows and rising embers
  for (uint8_t y = h - 1; y > 0; y--) {
    for (uint8_t x = 0; x < w; x++) {
      uint8_t mask_x = x & 0x0F;
      if (y < 8) {
        int16_t next_v = ((100 - fire_pcnt_) * fire_matrix_[y][mask_x] +
                          fire_pcnt_ * fire_matrix_[y - 1][mask_x]) /
                         100;
        next_v -= pgm_read_byte(&(kValueMask[y][mask_x]));
        uint8_t val = (next_v > 0) ? static_cast<uint8_t>(next_v) : 0;
        uint8_t hue = hue_add + pgm_read_byte(&(kHueMask[y][mask_x]));
        led_matrix_.setPixelColor(x, y, CHSV(hue, 255, val));
      } else if (sparkles) {
        CRGB below = led_matrix_.getPixelColor(x, y - 1);
        if (y == 8) {
          led_matrix_.setPixelColor(
              x, y, (below && random(0, 20) == 0) ? below : CRGB::Black);
        } else {
          led_matrix_.setPixelColor(x, y, below ? below : CRGB::Black);
        }
      }
    }
  }
  // Render bottom row interpolated with the next seed row
  for (uint8_t x = 0; x < w; x++) {
    uint8_t mask_x = x & 0x0F;
    uint8_t val = ((100 - fire_pcnt_) * fire_matrix_[0][mask_x] +
                   fire_pcnt_ * fire_line_[mask_x]) /
                  100;
    uint8_t hue = hue_add + pgm_read_byte(&(kHueMask[0][mask_x]));
    led_matrix_.setPixelColor(x, 0, CHSV(hue, 255, val));
  }
  fire_pcnt_ += 30;
  FastLED.show();
}

void EffectManager::effectFlyingBall(bool is_random_color, uint8_t ball_size) {
  if (!speed_timer_.isTick()) {
    return;
  }

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w <= ball_size || h <= ball_size || ball_size == 0) {
    return;
  }

  // Fixed-point scale (10 units = 1 pixel)
  constexpr int16_t kScale = 10;

  if (!ball_initialized_) {
    ball_coord_[0] = ((w - ball_size) * kScale) / 2;
    ball_coord_[1] = ((h - ball_size) * kScale) / 2;
    // Uniform straight diagonal velocity (no jittery 6 vs 5 step mismatch)
    ball_vector_[0] = random(0, 2) ? 4 : -4;
    ball_vector_[1] = random(0, 2) ? 3 : -3;
    ball_color_ = CHSV(random8(), 255, 255);
    ball_initialized_ = true;
  }

  const int16_t max_x = (w - ball_size) * kScale;
  const int16_t max_y = (h - ball_size) * kScale;

  // Move and bounce off walls with exact reflection
  if (ball_coord_[0] + ball_vector_[0] < 0) {
    ball_coord_[0] = -(ball_coord_[0] + ball_vector_[0]);
    ball_vector_[0] = -ball_vector_[0];
    if (is_random_color) {
      ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
    }
  } else if (ball_coord_[0] + ball_vector_[0] > max_x) {
    ball_coord_[0] = 2 * max_x - (ball_coord_[0] + ball_vector_[0]);
    ball_vector_[0] = -ball_vector_[0];
    if (is_random_color) {
      ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
    }
  } else {
    ball_coord_[0] += ball_vector_[0];
  }

  if (ball_coord_[1] + ball_vector_[1] < 0) {
    ball_coord_[1] = -(ball_coord_[1] + ball_vector_[1]);
    ball_vector_[1] = -ball_vector_[1];
    if (is_random_color) {
      ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
    }
  } else if (ball_coord_[1] + ball_vector_[1] > max_y) {
    ball_coord_[1] = 2 * max_y - (ball_coord_[1] + ball_vector_[1]);
    ball_vector_[1] = -ball_vector_[1];
    if (is_random_color) {
      ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
    }
  } else {
    ball_coord_[1] += ball_vector_[1];
  }

  led_matrix_.clear();

  // Sub-pixel circle center and radius in fixed-point units
  const int16_t radius = (ball_size * kScale) / 2;
  const int16_t center_x = ball_coord_[0] + radius - (kScale / 2);
  const int16_t center_y = ball_coord_[1] + radius - (kScale / 2);

  // Render anti-aliased round ball
  for (uint8_t x = 0; x < w; x++) {
    int16_t dx = static_cast<int16_t>(x) * kScale - center_x;
    if (dx < -radius - kScale || dx > radius + kScale) {
      continue;
    }

    for (uint8_t y = 0; y < h; y++) {
      int16_t dy = static_cast<int16_t>(y) * kScale - center_y;
      if (dy < -radius - kScale || dy > radius + kScale) {
        continue;
      }

      // Distance from pixel center to ball center
      int32_t dist_sq =
          static_cast<int32_t>(dx) * dx + static_cast<int32_t>(dy) * dy;
      int32_t outer_r = radius + (kScale / 2);

      if (dist_sq <= outer_r * outer_r) {
        uint16_t dist =
            static_cast<uint16_t>(sqrtf(static_cast<float>(dist_sq)));
        int16_t inner_r = radius - (kScale / 2);

        if (dist <= inner_r) {
          // Solid core of the ball
          led_matrix_.setPixelColor(x, y, ball_color_);
        } else {
          // Smooth anti-aliased edge (linear falloff across 1 pixel)
          uint8_t edge_alpha =
              static_cast<uint8_t>(((outer_r - dist) * 255) / kScale);
          CRGB edge_color = ball_color_;
          edge_color.nscale8(edge_alpha);
          led_matrix_.setPixelColor(x, y, edge_color);
        }
      }
    }
  }

  FastLED.show();
}

void EffectManager::effectFlyingBalls(bool ball_track, uint8_t track_step) {
  if (!speed_timer_.isTick()) {
    return;
  }
  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w < 2 || h < 2) {
    return;
  }
  if (!balls_initialized_) {
    for (uint8_t j = 0; j < kBallsAmount; j++) {
      balls_coord_[j][0] = random(0, w) * 10;
      balls_coord_[j][1] = random(0, h) * 10;
      balls_vector_[j][0] = (random(0, 2) ? 1 : -1) * random(4, 9);
      balls_vector_[j][1] = (random(0, 2) ? 1 : -1) * random(4, 9);
      balls_colors_[j] = CHSV(j * (255 / kBallsAmount), 255, 255);
    }
    balls_initialized_ = true;
  }
  if (!ball_track) {
    led_matrix_.clear();
  } else {
    led_matrix_.fade(track_step);
  }
  const int16_t max_x = (w - 1) * 10;
  const int16_t max_y = (h - 1) * 10;
  for (uint8_t j = 0; j < kBallsAmount; j++) {
    for (uint8_t i = 0; i < 2; i++) {
      balls_coord_[j][i] += balls_vector_[j][i];
      if (balls_coord_[j][i] < 0) {
        balls_coord_[j][i] = 0;
        balls_vector_[j][i] = -balls_vector_[j][i];
      }
    }
    if (balls_coord_[j][0] > max_x) {
      balls_coord_[j][0] = max_x;
      balls_vector_[j][0] = -balls_vector_[j][0];
    }
    if (balls_coord_[j][1] > max_y) {
      balls_coord_[j][1] = max_y;
      balls_vector_[j][1] = -balls_vector_[j][1];
    }
    led_matrix_.setPixelColor(static_cast<uint8_t>(balls_coord_[j][0] / 10),
                              static_cast<uint8_t>(balls_coord_[j][1] / 10),
                              balls_colors_[j]);
  }
  FastLED.show();
}

void EffectManager::shufflePixelOrder() {
  uint16_t count = led_matrix_.pixels_count();
  if (count > kMaxPixels) {
    count = kMaxPixels;
  }
  for (uint16_t i = 0; i < count; i++) {
    pixel_order_[i] = static_cast<uint8_t>(i);
  }
  for (uint16_t i = count - 1; i > 0; i--) {
    uint16_t j = random(0, i + 1);
    uint8_t tmp = pixel_order_[i];
    pixel_order_[i] = pixel_order_[j];
    pixel_order_[j] = tmp;
  }
}

void EffectManager::effectPixelFill() {
  if (!speed_timer_.isTick()) {
    return;
  }

  if (!speed_timer_changed_) {
    changeSpeedTimer(40);
  }

  uint16_t count = led_matrix_.pixels_count();
  if (count == 0) {
    return;
  }
  if (count > kMaxPixels) {
    count = kMaxPixels;
  }
  if (!pixel_order_initialized_) {
    shufflePixelOrder();
    pixel_fill_step_ = 0;
    pixel_filling_ = true;
    pixel_order_initialized_ = true;
  }
  uint8_t target_idx = pixel_order_[pixel_fill_step_];
  if (pixel_filling_) {
    led_matrix_.setPixelColor(target_idx, CHSV(random8(), 255, 255));
  } else {
    led_matrix_.setPixelColor(target_idx, CRGB::Black);
  }
  pixel_fill_step_++;
  if (pixel_fill_step_ >= count) {
    pixel_fill_step_ = 0;
    pixel_filling_ = !pixel_filling_;
    shufflePixelOrder();
  }
  FastLED.show();
}

void EffectManager::initIcicles() {
  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h < 4) {
    return;
  }
  uint8_t max_w = (w > kMaxMatrixWidth) ? kMaxMatrixWidth : w;
  const uint8_t min_len = 2;
  uint8_t max_len = (h / 2) - 1;
  if (max_len < min_len) {
    max_len = min_len;
  }
  uint8_t prev_len = 0;
  for (uint8_t x = 0; x < max_w; x++) {
    uint8_t len = min_len;
    for (uint8_t attempt = 0; attempt < 5; attempt++) {
      len = random(min_len, max_len + 1);
      if (len != prev_len) {
        break;
      }
    }
    icicle_lengths_[x] = len;
    icicle_glint_[x] = 0;
    prev_len = len;
  }
  icicles_initialized_ = true;
}

void EffectManager::effectIcicles() {
  if (!speed_timer_.isTick()) {
    return;
  }
  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w == 0 || h < 4) {
    return;
  }
  uint8_t max_w = (w > kMaxMatrixWidth) ? kMaxMatrixWidth : w;
  if (!icicles_initialized_) {
    initIcicles();
  }
  // Decay active tip glints
  uint8_t active_glints = 0;
  for (uint8_t x = 0; x < max_w; x++) {
    if (icicle_glint_[x] > 0) {
      active_glints++;
      icicle_glint_[x] = (icicle_glint_[x] > 65) ? (icicle_glint_[x] - 65) : 0;
    }
  }
  // Trigger up to 2 simultaneous white tip flashes
  if (active_glints < 2 && random(0, 2) == 0) {
    uint8_t candidate = random(0, max_w);
    if (icicle_glint_[candidate] == 0) {
      icicle_glint_[candidate] = 255;
    }
  }
  // Render blue icicle bodies and blinking white tips
  for (uint8_t x = 0; x < max_w; x++) {
    uint8_t len = icicle_lengths_[x];
    for (uint8_t i = 0; i < h; i++) {
      uint8_t y = h - 1 - i;
      if (i < len) {
        uint8_t hue = (i < 6) ? (156 - i) : 150;
        uint8_t sat = (i * 12 < 85) ? (255 - i * 12) : 170;
        uint8_t val = (210 + i * 7 > 255) ? 255 : (210 + i * 7);
        led_matrix_.setPixelColor(x, y, CHSV(hue, sat, val));
      } else if (i == len && icicle_glint_[x] > 0) {
        CRGB tip_color = blend(CRGB(0, 80, 255), CRGB::White, icicle_glint_[x]);
        tip_color.nscale8(icicle_glint_[x]);
        led_matrix_.setPixelColor(x, y, tip_color);
      } else {
        led_matrix_.setPixelColor(x, y, CRGB::Black);
      }
    }
  }
  FastLED.show();
}

void EffectManager::initChristmasTree() {
  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w < 6 || h < 8) {
    return;
  }
  struct LightPos {
    uint8_t x;
    uint8_t y;
  };
  // Bulb positions relative to a 14x13 matrix
  const LightPos coords[kMaxGarlandLights] = {
      {6, 10}, {7, 9}, {5, 8},  {8, 8}, {6, 7}, {4, 6}, {8, 6},
      {3, 5},  {7, 5}, {10, 5}, {5, 4}, {8, 3}, {2, 2}, {11, 2}};
  int8_t shift_x = (static_cast<int8_t>(w) - 14) / 2;
  for (uint8_t i = 0; i < kMaxGarlandLights; i++) {
    int8_t lx = static_cast<int8_t>(coords[i].x) + shift_x;
    garland_[i].x = (lx >= 0 && lx < w) ? static_cast<uint8_t>(lx) : (w / 2);
    garland_[i].y = (coords[i].y < h) ? coords[i].y : (h - 2);
    garland_[i].hue = random8();
    garland_[i].brightness = (i % 3 == 0) ? 255 : 0;
  }
  tree_initialized_ = true;
}

void EffectManager::effectChristmasTree() {
  if (!speed_timer_.isTick()) {
    return;
  }
  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w < 6 || h < 8) {
    return;
  }
  if (!tree_initialized_) {
    initChristmasTree();
  }
  led_matrix_.clear();
  // Half-widths of tree foliage rows (y = 0..12)
  const uint8_t tree_half_width[13] = {0, 0, 6, 5, 4, 5, 4, 3, 4, 3, 2, 1, 0};
  const uint8_t left_center = (w / 2) - 1;
  const uint8_t right_center = w / 2;
  // Draw trunk (y = 0..1)
  const CRGB trunk_color = CRGB(90, 45, 10);
  for (uint8_t y = 0; y < 2 && y < h; y++) {
    led_matrix_.setPixelColor(left_center, y, trunk_color);
    led_matrix_.setPixelColor(right_center, y, trunk_color);
  }
  // Draw foliage tiers (y = 2..11)
  for (uint8_t y = 2; y <= 11 && y < h; y++) {
    uint8_t hw = tree_half_width[y];
    for (uint8_t dx = 0; dx < hw; dx++) {
      uint8_t val = (dx == hw - 1) ? 140 : 95;
      CRGB needle_color = CHSV(96, 255, val);
      if (left_center >= dx) {
        led_matrix_.setPixelColor(left_center - dx, y, needle_color);
      }
      if (right_center + dx < w) {
        led_matrix_.setPixelColor(right_center + dx, y, needle_color);
      }
    }
  }
  // Draw pulsing top star (y = 12)
  if (h >= 13) {
    uint8_t star_pulse = beatsin8(30, 180, 255);
    CRGB star_color = blend(CRGB::Red, CRGB::Gold, star_pulse);
    led_matrix_.setPixelColor(left_center, 12, star_color);
    led_matrix_.setPixelColor(right_center, 12, star_color);
  }
  // Update and blend blinking garland bulbs
  uint8_t active_lights = 0;
  for (uint8_t i = 0; i < kMaxGarlandLights; i++) {
    if (garland_[i].brightness > 0) {
      active_lights++;
      garland_[i].brightness =
          (garland_[i].brightness > 28) ? (garland_[i].brightness - 28) : 0;
    }
  }
  if (active_lights < 5 && random(0, 2) == 0) {
    uint8_t idx = random(0, kMaxGarlandLights);
    if (garland_[idx].brightness == 0) {
      const uint8_t palette_hues[5] = {0, 32, 160, 215, 128};
      garland_[idx].hue = palette_hues[random(0, 5)];
      garland_[idx].brightness = 255;
    }
  }
  for (uint8_t i = 0; i < kMaxGarlandLights; i++) {
    if (garland_[i].brightness > 0) {
      CRGB bg = led_matrix_.getPixelColor(garland_[i].x, garland_[i].y);
      CRGB bulb = CHSV(garland_[i].hue, 240, 255);
      led_matrix_.setPixelColor(garland_[i].x, garland_[i].y,
                                blend(bg, bulb, garland_[i].brightness));
    }
  }
  FastLED.show();
}

void EffectManager::effectSnowman() {
  if (!speed_timer_.isTick()) {
    return;
  }
  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w < 10 || h < 12) {
    return;
  }
  led_matrix_.clear();
  const int8_t sx = (static_cast<int8_t>(w) - 14) / 2;
  auto putPixel = [&](int8_t x, int8_t y, CRGB color) {
    int8_t px = x + sx;
    if (px >= 0 && px < w && y >= 0 && y < h) {
      led_matrix_.setPixelColor(static_cast<uint8_t>(px),
                                static_cast<uint8_t>(y), color);
    }
  };
  auto drawSpan = [&](int8_t x1, int8_t x2, int8_t y, CRGB color) {
    for (int8_t x = x1; x <= x2; x++) {
      putPixel(x, y, color);
    }
  };
  const CRGB snow_body = CRGB(175, 195, 215);
  const CRGB snow_shadow = CRGB(115, 140, 175);
  const CRGB hat_color = CRGB(35, 65, 160);
  const CRGB hat_band = CRGB(220, 20, 20);
  const CRGB scarf_color = CRGB(230, 15, 15);
  const CRGB carrot_color = CRGB(255, 85, 0);
  const CRGB wood_color = CRGB(110, 55, 15);
  const CRGB coal_color = CRGB(15, 15, 25);
  // Bottom snowball (y = 0..3)
  drawSpan(3, 10, 0, snow_body);
  drawSpan(2, 11, 1, snow_body);
  drawSpan(2, 11, 2, snow_body);
  drawSpan(3, 10, 3, snow_body);
  putPixel(3, 0, snow_shadow);
  putPixel(10, 0, snow_shadow);
  putPixel(2, 1, snow_shadow);
  putPixel(11, 1, snow_shadow);
  // Torso snowball (y = 4..6)
  drawSpan(3, 10, 4, snow_body);
  drawSpan(4, 9, 5, snow_body);
  drawSpan(4, 9, 6, snow_body);
  putPixel(3, 4, snow_shadow);
  putPixel(10, 4, snow_shadow);
  // Coal buttons
  putPixel(6, 1, coal_color);
  putPixel(6, 3, coal_color);
  putPixel(6, 5, coal_color);
  // Red scarf and hanging tail
  drawSpan(5, 8, 7, scarf_color);
  putPixel(8, 6, scarf_color);
  putPixel(8, 5, CRGB(180, 10, 10));
  // Head (y = 8..10)
  drawSpan(4, 9, 8, snow_body);
  drawSpan(4, 9, 9, snow_body);
  drawSpan(5, 8, 10, snow_body);
  // Eyes with periodic right-eye wink
  bool is_winking = (snowman_tick_ >= 22 && snowman_tick_ <= 26);
  putPixel(5, 9, coal_color);
  if (!is_winking) {
    putPixel(8, 9, coal_color);
  }
  // Carrot nose
  putPixel(6, 8, carrot_color);
  putPixel(7, 8, CRGB(255, 120, 0));
  // Winter hat (y = 11..12)
  drawSpan(4, 9, 11, hat_band);
  drawSpan(5, 8, 12, hat_color);
  // Branch arms with waving right arm
  putPixel(3, 5, wood_color);
  putPixel(2, 6, wood_color);
  bool wave_up = ((snowman_tick_ / 4) % 2 == 0) && (snowman_tick_ < 16);
  putPixel(10, 5, wood_color);
  if (wave_up) {
    putPixel(11, 6, wood_color);
    putPixel(12, 7, wood_color);
  } else {
    putPixel(11, 5, wood_color);
    putPixel(12, 4, wood_color);
  }
  // Background falling snowflakes along edges
  uint8_t flake_y1 = 12 - (snowman_tick_ % 13);
  uint8_t flake_y2 = 12 - ((snowman_tick_ + 6) % 13);
  putPixel(0, flake_y1, CRGB(90, 110, 130));
  putPixel(13, flake_y2, CRGB(90, 110, 130));
  snowman_tick_ = (snowman_tick_ + 1) % 32;
  FastLED.show();
}

void EffectManager::attachRTC(RTC_DS3231 *rtc, CRGB color) {
  rtc_ = rtc;
  clock_color_ = color;
}

bool EffectManager::isRtcConnected() const {
  if (rtc_ == nullptr) {
    return false;
  }
  Wire.beginTransmission(kRtcI2cAddress);
  return (Wire.endTransmission() == 0);
}

void EffectManager::effectClock() {
  if (!isRtcConnected()) {
    setEnabled(CLOCK, false);
    return;
  }

  DateTime dt = rtc_->now();
  if (!dt.isValid()) {
    return;
  }

  uint8_t sec = dt.second();
  if (sec == clock_last_sec_) {
    return;
  }
  clock_last_sec_ = sec;

  const uint8_t w = led_matrix_.width();
  const uint8_t h = led_matrix_.height();
  if (w < 14 || h < 12) {
    return;
  }

  const uint8_t sx = (w - 14) / 2;
  const uint8_t top_y = h - 6;
  const uint8_t bottom_y = 1;

  led_matrix_.clear();

  // Hours (HH)
  led_matrix_.drawDigit3x5(dt.hour() / 10, sx + 0, top_y, clock_color_);
  led_matrix_.drawDigit3x5(dt.hour() % 10, sx + 4, top_y, clock_color_);

  // Minutes (MM)
  led_matrix_.drawDigit3x5(dt.minute() / 10, sx + 7, top_y, clock_color_);
  led_matrix_.drawDigit3x5(dt.minute() % 10, sx + 11, top_y, clock_color_);

  // Seconds (SS)
  CRGB sec_color = clock_color_;
  sec_color.nscale8(180);
  led_matrix_.drawDigit3x5(sec / 10, sx + 4, bottom_y, sec_color);
  led_matrix_.drawDigit3x5(sec % 10, sx + 8, bottom_y, sec_color);

  FastLED.show();
}

void EffectManager::changeSpeedTimer(unsigned long interval) {
  speed_timer_.setInterval(interval);
  speed_timer_.reset();
  speed_timer_changed_ = true;
}

const uint8_t kValueMask[8][16] PROGMEM = {
    {32, 0, 0, 0, 0, 0, 0, 32, 32, 0, 0, 0, 0, 0, 0, 32},
    {64, 0, 0, 0, 0, 0, 0, 64, 64, 0, 0, 0, 0, 0, 0, 64},
    {96, 32, 0, 0, 0, 0, 32, 96, 96, 32, 0, 0, 0, 0, 32, 96},
    {128, 64, 32, 0, 0, 32, 64, 128, 128, 64, 32, 0, 0, 32, 64, 128},
    {160, 96, 64, 32, 32, 64, 96, 160, 160, 96, 64, 32, 32, 64, 96, 160},
    {192, 128, 96, 64, 64, 96, 128, 192, 192, 128, 96, 64, 64, 96, 128, 192},
    {255, 160, 128, 96, 96, 128, 160, 255, 255, 160, 128, 96, 96, 128, 160,
     255},
    {255, 192, 160, 128, 128, 160, 192, 255, 255, 192, 160, 128, 128, 160, 192,
     255}};

const uint8_t kHueMask[8][16] PROGMEM = {
    {1, 11, 19, 25, 25, 22, 11, 1, 1, 11, 19, 25, 25, 22, 11, 1},
    {1, 8, 13, 19, 25, 19, 8, 1, 1, 8, 13, 19, 25, 19, 8, 1},
    {1, 8, 13, 16, 19, 16, 8, 1, 1, 8, 13, 16, 19, 16, 8, 1},
    {1, 5, 11, 13, 13, 13, 5, 1, 1, 5, 11, 13, 13, 13, 5, 1},
    {1, 5, 11, 11, 11, 11, 5, 1, 1, 5, 11, 11, 11, 11, 5, 1},
    {0, 1, 5, 8, 8, 5, 1, 0, 0, 1, 5, 8, 8, 5, 1, 0},
    {0, 0, 1, 5, 5, 1, 0, 0, 0, 0, 1, 5, 5, 1, 0, 0},
    {0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0}};
