#include <Arduino.h>
#include <FastLED.h>
#include <RTClib.h>
#include <Wire.h>

#include "matrix.h"

// #define LED_PIN 9
#define COLOR_ORDER GRB
#define EFFECT_TIMEOUT_SEC 10
#define MODES_COUNT 7

Matrix m = Matrix(14, 13, RTD, 0);
byte currentMode = 0;
Timer modeTimer = Timer(10000);
RTC_DS3231 clock;

void setup() {
  Serial.begin(9600);

  Wire.begin();

  m.setup();
  modeTimer.setInterval(EFFECT_TIMEOUT_SEC * 1000);
}

void runEffects(byte mode) {
  switch (mode) {
    case 0:
      m.runningText("С НОВЫМ 2021 ГОДОМ!", 1);
      break;
    case 1:
      m.runningText("HAPPY NEW YEAR!", 2);
      break;
    case 2:
      m.runningText("Люблю Лерку!", 0xff0066);
      break;
    case 3:
      m.flag();
      break;
    case 4:
      m.firework();
      break;
    case 5:
      m.snowfall();
      break;
    case 6:
      DateTime now = clock.now();
      m.clock(now, 0xFFFF80);
      break;
  }
}

void nextMode() {
  if (currentMode == MODES_COUNT - 1) {
    currentMode = 0;
    return;
  }
  currentMode++;
}

void loop() {
  // runEffects(currentMode);
  // if (modeTimer.isTick()) {
  //   nextMode();
  //   modeTimer.reset();
  // }
}
