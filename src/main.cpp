#include <Arduino.h>
#include <EffectManager.h>
#include <LedMatrix.h>

namespace {

constexpr uint8_t kMatrixWidth = 16;
constexpr uint8_t kMatrixHeight = 16;
constexpr uint32_t kEffectDurationSec = 5;

} // namespace

LedMatrix led_matrix(kMatrixWidth, kMatrixHeight, kRtd, ZIGZAG);
EffectManager effects(led_matrix, kEffectDurationSec);

void setup() {
  led_matrix.setup();

  // Disable effects that require external hardware or are excluded from
  // rotation
  effects.setEnabled(EffectManager::CLOCK, false);
  effects.setEnabled(EffectManager::FLYING_BALL, false);
  effects.setEnabled(EffectManager::FLYING_BALLS, false);
}

void loop() { effects.run(); }
