#include <Arduino.h>
#include <FastLED.h>
#include <RTClib.h>
#include <Wire.h>

#include <Timer.h>

#include "matrix.h"

// #define LED_PIN 9
#define COLOR_ORDER GRB
#define EFFECT_TIMEOUT_SEC 10
#define MODES_COUNT 24

Matrix m = Matrix(14, 13, kRtd, 0);
byte current_mode = 0;
Timer mode_timer = Timer(10000);
RTC_DS3231 clock;

void setup()
{
  Serial.begin(9600);

  Wire.begin();

  m.setup();
  mode_timer.setInterval(EFFECT_TIMEOUT_SEC * 1000);
  // modeTimer.setInterval(600000);
}

void runEffects(byte mode)
{
  switch (mode)
  {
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
  {
    DateTime now = clock.now();
    m.clock(now, 0xFFFF80);
  }
  break;
  case 7:
    m.rainbowNoise();
    break;
  case 8:
    m.lavaNoise();
    break;
  case 9:
    m.plasmaNoise();
    break;
  case 10:
    m.cloudNoise();
    break;
  case 11:
    m.rainbowStripeNoise();
    break;
  case 12:
    m.zebraNoise();
    break;
  case 13:
    m.forestNoise();
    break;
  case 14:
    m.oceanNoise();
    break;
  case 15:
    m.rainbowDiagonalRoutine();
    break;
  case 16:
    m.madnessNoise();
    break;
  case 17:
    m.rainbowRoutine();
    break;
  case 18:
    m.ballRoutine();
    break;
  case 19:
    m.colorFlash();
    break;
  case 20:
    m.matrixRoutine();
    break;
  case 21:
    m.starfallRoutine();
    break;
  case 22:
    m.ballsRoutine();
    break;
  case 23:
    m.fireRoutine();
    break;
  }
}

void wifeEffects(byte mode)
{
  switch (mode)
  {
  case 0:
    m.snowfall();
    break;
  case 1:
    m.colorFlash();
    break;
  }
}

void nextMode()
{
  if (current_mode == MODES_COUNT - 1)
  {
    current_mode = 0;
    return;
  }
  current_mode++;
}

void loop()
{
  runEffects(current_mode);
  if (mode_timer.isTick())
  {
    nextMode();
    mode_timer.reset();
    m.clear();
  }
}
