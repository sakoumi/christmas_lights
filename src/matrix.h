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

/* 
 * Represents connection corner and led signal direction
 */
enum MatrixConnection
{
    kLbu, // left bottom corner with up direction
    kLbr, // left bottom corner with right direction
    kRbu, // right bottom corner with up direction
    kRbl, // right bottom corner with left direction
    kLtr, // left top corner with right direction
    lLtd, // left top corner with down direction
    kRtl, // right top corner with left direction
    kRtd  // right top corner with down direction
};

class Matrix
{

private:
    const byte kLetterWidht = 5;
    const byte kLetterHeight = 8;

    byte m_width_;                  // matrix width
    byte m_height_;                 // matrix height
    MatrixConnection m_connection_; // connection corner
    byte m_type_ = 0;               // 0 - zigzag, 1 - parallel

    uint16_t pixels_count_;
    CRGB *leds_;

    // The 16 bit version of our coordinates
    uint16_t noise_x_;
    uint16_t noise_y_;
    uint16_t noise_z_;

    uint16_t noise_speed_ = 20; // speed is set dynamically once we've started up
    // uint16_t noise_scale_ = 30; // scale is set dynamically once we've started up

    byte ihue_ = 0;

    byte **noise_;

    Timer _timer = Timer(100);
    byte text_height_ = 2;             // высота, на которой бежит текст (от низа матрицы)
    bool text_direction_ = true;       // 1 - по горизонтали, 0 - по вертикали
    bool mirror_vertically_ = false;   // отразить текст по вертикали (0 / 1)
    bool mirror_horizontally_ = false; // отразить текст по горизонтали (0 / 1)

    // ball routine вынести отсюда
    int coord_b_[2];
    int8_t vector_b_[2];
    CRGB ball_color_;
    bool is_random_ball_color = true;
    byte ball_size = 3;
    //-----------------------------

    // ballsRoutine configuration
    static const byte kBallsAmount = 3;
    int coord[kBallsAmount][2];
    int8_t vector_[kBallsAmount][2];
    CRGB ball_colors_[kBallsAmount];

    bool clear_path_ = true;  // очищать путь
    bool ball_track_ = true;  // (0 / 1) - вкл/выкл следы шариков
    bool draw_walls_ = false; // режим с рисованием препятствий для шаров (не работает на ESP и STM32)
    byte track_step_ = 70;    // длина хвоста шарика (чем больше цифра, тем хвост короче)
    CRGB global_color_ = CRGB::Lime;
    //-----------------------------

    // fire
    unsigned char matrix_value_[8][16];
    unsigned char *line_;
    int pcnt_ = 0;

    const bool sparkles = true; // вылетающие угольки вкл выкл
    const byte hue_add = 0;     // добавка цвета в огонь (от 0 до 230) - меняет весь цвет пламени
    //-----------------------------

    void drawCircle(byte x0, byte y0, byte r, CRGB c);
    void drawLetter(byte index, byte letter, int16_t offset, uint32_t color);
    void drawDigit3x5(byte digit, byte x, byte y, CRGB color);
    void drawNoise(CRGBPalette16 colorPalette, uint16_t noiseScale, byte colorLoop);
    void fade(byte step);
    void fadePixel(byte x, byte y, byte step);

    byte getLetter(byte font, byte row);
    uint16_t getPixelIndex(byte x, byte y);
    void setPixelColor(byte x, byte y, CRGB color);
    void setPixelColor(uint16_t idx, CRGB color);
    CRGB getPixelColor(byte x, byte y);
    CRGB getPixelColor(uint16_t idx);

public:
    Matrix(byte width, byte height, MatrixConnection matrix_conn, byte matrix_type);
    void clear();
    void setup();

    void ballRoutine();
    void ballsRoutine();
    void clock(DateTime dt, CRGB color);
    void cloudNoise();
    void colorFlash();
    void fireRoutine();
    void firework();
    void flag();
    void forestNoise();
    void lavaNoise();
    void madnessNoise();
    void matrixRoutine();
    void oceanNoise();
    void plasmaNoise();
    void rainbowDiagonalRoutine();
    void rainbowNoise();
    void rainbowRoutine();
    void rainbowStripeNoise();
    void runningText(String text, uint32_t color);
    void snowfall();
    void starfallRoutine();
    void zebraNoise();
};

const unsigned char kValueMask[8][16] PROGMEM = {
    {32, 0, 0, 0, 0, 0, 0, 32, 32, 0, 0, 0, 0, 0, 0, 32},
    {64, 0, 0, 0, 0, 0, 0, 64, 64, 0, 0, 0, 0, 0, 0, 64},
    {96, 32, 0, 0, 0, 0, 32, 96, 96, 32, 0, 0, 0, 0, 32, 96},
    {128, 64, 32, 0, 0, 32, 64, 128, 128, 64, 32, 0, 0, 32, 64, 128},
    {160, 96, 64, 32, 32, 64, 96, 160, 160, 96, 64, 32, 32, 64, 96, 160},
    {192, 128, 96, 64, 64, 96, 128, 192, 192, 128, 96, 64, 64, 96, 128, 192},
    {255, 160, 128, 96, 96, 128, 160, 255, 255, 160, 128, 96, 96, 128, 160, 255},
    {255, 192, 160, 128, 128, 160, 192, 255, 255, 192, 160, 128, 128, 160, 192, 255}};

const unsigned char kHueMask[8][16] PROGMEM = {
    {1, 11, 19, 25, 25, 22, 11, 1, 1, 11, 19, 25, 25, 22, 11, 1},
    {1, 8, 13, 19, 25, 19, 8, 1, 1, 8, 13, 19, 25, 19, 8, 1},
    {1, 8, 13, 16, 19, 16, 8, 1, 1, 8, 13, 16, 19, 16, 8, 1},
    {1, 5, 11, 13, 13, 13, 5, 1, 1, 5, 11, 13, 13, 13, 5, 1},
    {1, 5, 11, 11, 11, 11, 5, 1, 1, 5, 11, 11, 11, 11, 5, 1},
    {0, 1, 5, 8, 8, 5, 1, 0, 0, 1, 5, 8, 8, 5, 1, 0},
    {0, 0, 1, 5, 5, 1, 0, 0, 0, 0, 1, 5, 5, 1, 0, 0},
    {0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0}};
