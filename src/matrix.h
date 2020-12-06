#include <Arduino.h>
#include <FastLED.h>
#include "timer.h"

#ifndef COLOR_ORDER
#define COLOR_ORDER GRB
#endif

#ifndef LED_PIN
#define LED_PIN 9
#endif

/* represents connection corner and direction
 *  LBU - left bottom corner with up direction
 *  LBR - left bottom corner with right direction
 *  RBU - right bottom corner with up direction
 *  RBL - right bottom corner with left direction
 *  LTR - left top corner with right direction
 *  LTD - left top corner with down direction
 *  RTL - right top corner with left direction
 *  RTD - right top corner with down direction
 */
enum MATRIX_CONN { LBU, LBR, RBU, RBL, LTR, LTD, RTL, RTD };

class Matrix {

    private:
        MATRIX_CONN _matrix_conn;    // matrix connection type
        byte _width = 0;             // matrix width
        byte _height = 0;            // matrix height
        byte _matrix_type = 0;       // 0 - zigzag, 1 - parallel
        byte _pixels_count;
        CRGB* _leds;
        Timer _timer = Timer(100);

        void writeCircle(byte x0, byte y0, byte r, CRGB c);

    public:
        Matrix(byte width, byte height, MATRIX_CONN matrix_conn, byte matrix_type);
        void setPixelColor(byte x, byte y, CRGB color);
        void setup();
        uint16_t getPixelIndex(byte x, byte y);
        void flag();
        void firework();
};
