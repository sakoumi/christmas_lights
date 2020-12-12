#include <Arduino.h>
#include <FastLED.h>
#include <RTClib.h>

#include <Timer.h>

#include "text.h"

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
        const byte LETTER_WIDHT = 5;
        const byte LETTER_HEIGHT = 8;

        MATRIX_CONN _matrix_conn;          // matrix connection type
        byte _width = 0;                   // matrix width
        byte _height = 0;                  // matrix height
        byte _matrix_type = 0;             // 0 - zigzag, 1 - parallel
        uint16_t _pixels_count;
        CRGB* _leds;
        Timer _timer = Timer(100);
        byte _text_height = 2;             // высота, на которой бежит текст (от низа матрицы)
        bool _text_direction = true;       // 1 - по горизонтали, 0 - по вертикали
        bool _mirror_vertically = false;   // отразить текст по вертикали (0 / 1)
        bool _mirror_horizontally = false; // отразить текст по горизонтали (0 / 1)

        void drawCircle(byte x0, byte y0, byte r, CRGB c);
        void drawLetter(uint8_t index, uint8_t letter, int16_t offset, uint32_t color);
        uint8_t getLetter(uint8_t font, uint8_t row);
        uint16_t getPixelIndex(byte x, byte y);
        void setPixelColor(byte x, byte y, CRGB color);
        uint32_t getPixelColor(byte x, byte y);
        uint32_t getPixelColor(uint16_t idx);
        void drawDigit3x5(byte digit, byte x, byte y, CRGB color);

    public:
        Matrix(byte width, byte height, MATRIX_CONN matrix_conn, byte matrix_type);
        void setup();

        void flag();
        void firework();
        void runningText(String text, uint32_t color);
        void clock(DateTime dt, uint32_t color);
        void snowfall();
};
