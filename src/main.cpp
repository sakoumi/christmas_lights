#include <Arduino.h>
#include <EffectManager.h>
#include <LedMatrix.h>

namespace {

constexpr uint8_t kMatrixWidth = 14;
constexpr uint8_t kMatrixHeight = 13;
constexpr uint32_t kEffectDurationSec = 30;

} // namespace

LedMatrix led_matrix(kMatrixWidth, kMatrixHeight, kRtd, ZIGZAG);
EffectManager effects(led_matrix, kEffectDurationSec);

void setup() {
  led_matrix.setup();

  // Disable effects that require external hardware or are excluded from
  // rotation
  effects.setEnabled(EffectManager::CLOCK, false);
}

void loop() { effects.run(); }
