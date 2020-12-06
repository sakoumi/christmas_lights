#include <Arduino.h>
#include <FastLED.h>
#include "matrix.h"

// #define LED_PIN 9
#define COLOR_ORDER GRB

Matrix m = Matrix(14, 13, RTD, 0);

void setup() {
  Serial.begin(9600);
  m.setup();
}

void loop() {
  // m.flag();
  // delay(10000);
  m.firework();
}
