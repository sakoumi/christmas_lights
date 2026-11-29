#include <Arduino.h>
#include <EffectManager.h>
#include <LedMatrix.h>
#include <RTClib.h>
#include <Wire.h>

namespace {

constexpr uint8_t kMatrixWidth = 14;
constexpr uint8_t kMatrixHeight = 13;
constexpr uint32_t kEffectDurationSec = 30;

} // namespace

LedMatrix led_matrix(kMatrixWidth, kMatrixHeight, kRtd, ZIGZAG);
EffectManager effects(led_matrix, kEffectDurationSec);
RTC_DS3231 rtc;

void setup() {
  led_matrix.setup();
  Wire.begin();

#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);
#endif

  if (rtc.begin()) {
    if (rtc.lostPower()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    effects.attachRTC(&rtc, CRGB::Cyan);
    effects.setEnabled(EffectManager::CLOCK, true);
  } else {
    effects.setEnabled(EffectManager::CLOCK, false);
  }
}

void loop() { effects.run(); }
