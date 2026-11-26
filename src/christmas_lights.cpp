#include <Arduino.h>
#include <FastLED.h>
#include <RTClib.h>
#include <Wire.h>

#include <Timer.h>

#include "matrix.h"

#define LED_PIN 9
#define COLOR_ORDER GRB
#define EFFECT_TIMEOUT_SEC 30
#define MODES_COUNT 22
#define WIDTH 14
#define HEIGHT 13

Matrix m = Matrix(WIDTH, HEIGHT, lLtd, 0);
byte current_mode = 0;
Timer mode_timer = Timer(10000);
RTC_DS3231 clock;

void setup() {
  Serial.begin(9600);
  clock.begin();

  Wire.begin();

  m.setup();
  mode_timer.setInterval(EFFECT_TIMEOUT_SEC * 1000);
}

void runEffects(byte mode) {
  switch (mode) {
  case 0:
    m.runningText("С НОВЫМ 2027 ГОДОМ!", 1);
    break;
  case 1:
    m.runningText("HAPPY NEW YEAR!", 2);
    break;
  case 2:
    m.fireRoutine();
    break;
  case 3:
    m.firework();
    break;
  case 4:
    m.snowfall();
    break;
  case 5: {
    DateTime now = clock.now();
    m.clock(now, 0xFFFF80);
  } break;
  case 6:
    m.rainbowNoise();
    break;
  case 7:
    m.lavaNoise();
    break;
  case 8:
    m.plasmaNoise();
    break;
  case 9:
    m.cloudNoise();
    break;
  case 10:
    m.rainbowStripeNoise();
    break;
  case 11:
    m.zebraNoise();
    break;
  case 12:
    m.forestNoise();
    break;
  case 13:
    m.oceanNoise();
    break;
  case 14:
    m.rainbowDiagonalRoutine();
    break;
  case 15:
    m.madnessNoise();
    break;
  case 16:
    m.rainbowRoutine();
    break;
  case 17:
    m.ballRoutine();
    break;
  case 18:
    m.colorFlash();
    break;
  case 19:
    m.matrixRoutine();
    break;
  case 20:
    m.starfallRoutine();
    break;
  case 21:
    m.ballsRoutine();
    break;
  }
}

void wifeEffects(byte mode) {
  switch (mode) {
  case 0:
    m.snowfall();
    break;
  case 1:
    m.colorFlash();
    break;
  }
}

void nextMode() {
  if (current_mode == MODES_COUNT - 1) {
    current_mode = 0;
    return;
  }
  current_mode++;
}

void loop() {
  runEffects(current_mode);
  if (mode_timer.isTick()) {
    nextMode();
    mode_timer.reset();
    m.clear();
  }
}
