#include "matrix.h"

Matrix::Matrix(byte width, byte height, MATRIX_CONN matrix_conn, byte matrix_type) {
    _width = width;
    _height = height;
    _pixels_count = _width * _height;
    _matrix_type = matrix_type;
    _matrix_conn = matrix_conn;
    _leds = new CRGB[_pixels_count];
}

uint16_t Matrix::getPixelIndex(byte x, byte y) {
    byte _x;
    byte _y;
    byte _w;
    switch (_matrix_conn)
    {
    case LBR:
        _w = _width;
        _x = x;
        _y = y;
        break;
    case LBU:
        _w = _height;
        _x = y;
        _y = x;
        break;
    case LTR:
        _w = _width;
        _x = x;
        _y = (_height - y - 1);
        break;
    case LTD:
        _w = _height;
        _x = (_height - y - 1);
        _y = x;
        break;
    case RTL:
        _w = _width;
        _x = (_width - x - 1);
        _y = (_height - y - 1);
        break;
    case RTD:
        _w = _height;
        _x = (_height - y - 1);
        _y = (_width - x - 1);
        break;
    case RBL:
        _w = _width;
        _x = (_width - x - 1);
        _y = y;
        break;
    case RBU:
        _w = _height;
        _x =  y;
        _y = (_width - x - 1);
        break;
    default:
        _w = _width;
        _x =  x;
        _y = y;
        break;
    }

    if (_y % 2 == 0 || _matrix_type == 1) {
        return (_y * _w + _x);
    }
    return (_y * _w + _w - _x - 1);
}

void Matrix::setPixelColor(byte x, byte y, CRGB color) {
    if ( x < 0 || y < 0 || x > _width - 1 || y > _height - 1 ) {
        return;
    }
    uint16_t idx = getPixelIndex(x, y);
    _leds[idx] = color;
}

void Matrix::setup() {
    FastLED.addLeds<WS2812, LED_PIN, COLOR_ORDER>(_leds, _pixels_count).setCorrection( TypicalLEDStrip );
    FastLED.setBrightness(200);
    FastLED.clear();
    FastLED.show();

    randomSeed(analogRead(0) + analogRead(1));
}

void Matrix::flag() {
    FastLED.clear();
    int rowsInGroup = _height / 3;
    for (int i = 0; i < _height; i++) {
        int group = i / rowsInGroup;
        CRGB color = CRGB(0, 0, 0);
        if (group == 0 || group == 2) {
            color = CRGB(255, 255, 255);
        } else if (group == 1) {
            color = CRGB(255, 0, 0);
        }

        for (int j = 0; j < _width; j++) {
            setPixelColor(j, i, color);
        }        
    }
    FastLED.show();
}

void Matrix::firework() {
    byte x = random8(_width);
    byte y = random8(_height);

    float l_top = sqrtf(sq(x) + sq(_height - y));
    float l_bottom = sqrtf(sq(x) + sq(y));
    float r_top = sqrtf(sq(_width - x) + sq(_height - y));
    float r_bottom = sqrtf(sq(_width - x) + sq(y));

    byte max_radius = byte(max(max(l_top, l_bottom), max(r_top, r_bottom)));
    byte cur_radius = 1;
    byte hue = 0;

    while (cur_radius < max_radius) {
        if (_timer.isTick()) {
            hue += 3;
            FastLED.clear();
            writeCircle(x, y, cur_radius, CHSV((byte)(hue + cur_radius * float(255 / _width)), 255, 255));
            // byte nX = _width - x - 1;
            // byte nY = _height - y - 1;
            // writeCircle(nX, nY, cur_radius, CHSV((byte)(hue + cur_radius * float(255 / _width)), 255, 255));
            // byte nnX = nX / 2;
            // byte nnY = nY / 2;
            // writeCircle(nnX, nnY, cur_radius, CHSV((byte)(hue + cur_radius * float(255 / _width)), 255, 255));
            FastLED.show();
            cur_radius++;
            _timer.reset();
        }
    }
}

void Matrix::writeCircle(byte x0, byte y0, byte r, CRGB c) {
    int8_t x = 0;
    int8_t y = r;
    int8_t delta = 1 - 2 * r;

    while (y >= 0) {
        if ((x0 + x < _width) && (y0 + y < _height)) {
            setPixelColor(x0 + x, y0 + y, c);
        }

        if ((x0 + x < _width) && (y0 - y >= 0)) {
            setPixelColor(x0 + x, y0 - y, c);
        }
            
        if ((x0 - x >= 0) && (y0 + y < _height)) {
            setPixelColor(x0 - x, y0 + y, c);
        }
            
        if ((x0 - x >= 0) && (y0 - y >= 0)) {
            setPixelColor(x0 - x, y0 - y, c);
        }

        int8_t error = 2 * (delta + y) - 1;

        if ((delta < 0) && (error <= 0)) {
            x += 1;
            delta += (2 * x + 1);
            continue;
        }
        if ((delta > 0) && (error > 0)) {
            y -= 1;
            delta -= (2 * y + 1);
            continue;
        }
        x += 1;
        delta += (2 * (x - y));
        y -= 1;
    }
}
