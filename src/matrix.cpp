#include "matrix.h"

Matrix::Matrix(byte width, byte height, MATRIX_CONN matrix_conn, byte matrix_type) {
    _width = width;
    _height = height;
    _pixels_count = _width * _height;
    _matrix_type = matrix_type;
    _matrix_conn = matrix_conn;
    _leds = new CRGB[_pixels_count];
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
    _timer.setInterval(100);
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
            drawCircle(x, y, cur_radius, CHSV((byte)(hue + cur_radius * float(255 / _width)), 255, 255));
            // byte nX = _width - x - 1;
            // byte nY = _height - y - 1;
            // drawCircle(nX, nY, cur_radius, CHSV((byte)(hue + cur_radius * float(255 / _width)), 255, 255));
            // byte nnX = nX / 2;
            // byte nnY = nY / 2;
            // drawCircle(nnX, nnY, cur_radius, CHSV((byte)(hue + cur_radius * float(255 / _width)), 255, 255));
            FastLED.show();
            cur_radius++;
            _timer.reset();
        }
    }
}

void Matrix::runningText(String text, uint32_t color) {
    _timer.setInterval(100);
    int8_t offset = _width;
    bool isFullText = false;

    while (!isFullText) {
        if (_timer.isTick()) {
            FastLED.clear();

            byte i = 0, j = 0;

            while (text[i] != '\0') {
                if ((byte)text[i] > 191) {
                    i++;
                } else {
                    drawLetter(j, text[i], offset + j * (LETTER_WIDHT + 1), color); // LETTER_WIDHT + 1  - means letter plus empty line
                    i++;
                    j++;
                }
            }

            isFullText = false;
            offset--;
            if (offset < -j * (LETTER_WIDHT + 1)) {
                offset = _width + 3;
                isFullText = true;
            }
        
            FastLED.show();
        }
    }
}

void Matrix::snowfall() {
    _timer.setInterval(130);

    if (_timer.isTick()) {
        for (byte x = 0; x < _width; x++) {
            for (byte y = 0; y < _height - 1; y++) {
                uint32_t c = getPixelColor(x, y +1);
                setPixelColor(x, y, c);
            }
        }
    
        for (byte x = 0; x < _width; x++) {
            uint32_t c = getPixelColor(x, _height - 2);
            byte snow_dense = 10; // плотность снега
                
            if (c == 0 && (random(0, snow_dense) == 0)) {
                setPixelColor(x, _height - 1, 0xE0FFFF - 0x101010 * random(0, 4));
            } else {
                setPixelColor(x, _height -1 , 0x000000);
            }
        }

        FastLED.show();
    }
}

void Matrix::clock(DateTime dt, uint32_t color) {
    _timer.setInterval(1000);

    if (_timer.isTick()) {
        FastLED.clear();

        drawDigit3x5(dt.hour() / 10, 0, 7, color);
        drawDigit3x5(dt.hour() % 10, 4, 7, color);

        drawDigit3x5(dt.minute() / 10, 7, 7, color);
        drawDigit3x5(dt.minute() % 10, 11, 7, color);

        drawDigit3x5(dt.second() / 10, 4, 1, color);
        drawDigit3x5(dt.second() % 10, 7, 1, color);

        FastLED.show();
    }
}

uint8_t Matrix::getLetter(uint8_t font, uint8_t row) {
    font = font - '0' + 16;
    
    if (font <= 90) {
        return pgm_read_byte(&(fontHEX[font][row]));
    } else if (font >= 112 && font <= 159) {
        return pgm_read_byte(&(fontHEX[font - 17][row]));
    } else if (font >= 96 && font <= 111) {
        return pgm_read_byte(&(fontHEX[font + 47][row]));
    }

    return 0;
}

void Matrix::drawCircle(byte x0, byte y0, byte r, CRGB c) {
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

void Matrix::drawDigit3x5(byte digit, byte x, byte y, CRGB color) {
    if (digit > 9) {
        return;
    }
    
    for (byte i = 0; i < 3; i++) {
        byte thisByte = pgm_read_byte(&(font3x5[digit][i]));
        
        for (byte j = 0; j < 5; j++) {
            if (i + x > _width || j + y > _height) {
                continue;
            }
            
            if (thisByte & (1 << j)) {
                setPixelColor(i + x, j + y, color);
            }
        }
    }
}

void Matrix::drawLetter(uint8_t index, uint8_t letter, int16_t offset, uint32_t color) {
    int8_t start_pos = 0, finish_pos = LETTER_WIDHT;
    CRGB letterColor;
    
    if (color == 1) {
        letterColor = CHSV(byte(offset * 10), 255, 255);
    } else if (color == 2) {
        letterColor = CHSV(byte(index * 30), 255, 255);
    } else {
        letterColor = color;
    }

    if (offset < -LETTER_WIDHT || offset > _width) {
        return;
    }
    
    if (offset < 0) {
        start_pos = -offset;
    }

    if (offset > (_width - LETTER_WIDHT)) {
        finish_pos = _width - offset;
    }
    
    for (byte i = start_pos; i < finish_pos; i++) {
        int thisByte;
        
        if (_mirror_vertically) {
            thisByte = getLetter((byte)letter, LETTER_WIDHT - 1 - i);
        } else {
            thisByte = getLetter((byte)letter, i);
        }

        for (byte j = 0; j < LETTER_HEIGHT; j++) {
            boolean thisBit;

            if (_mirror_horizontally) {
                thisBit = thisByte & (1 << j);
            } else {
                thisBit = thisByte & (1 << (LETTER_HEIGHT - 1 - j));
            }

            // рисуем столбец (i - горизонтальная позиция, j - вертикальная)
            if (_text_direction) {
                if (thisBit) {
                    setPixelColor(offset + i, _text_height + j, letterColor);
                } else {
                    setPixelColor(offset + i, _text_height + j, 0x000000);
                }
            } else {
                if (thisBit) {
                    setPixelColor(i, offset + _text_height + j,letterColor);
                } else {
                    setPixelColor(i, offset + _text_height + j, 0x000000);
                }
            }
        }
    }
}

uint32_t Matrix::getPixelColor(byte x, byte y) {
    if ( x < 0 || y < 0 || x > _width - 1 || y > _height - 1 ) {
        return 0x000000;
    }
    uint16_t idx = getPixelIndex(x, y);

    return getPixelColor(idx);
}

uint32_t Matrix::getPixelColor(uint16_t idx) {
    if (idx < 0 || idx > _pixels_count - 1) {
        return 0x000000;
    }
    CRGB pixel = _leds[idx];

    return (((uint32_t)pixel.r << 16) | ((long)pixel.g << 8) | ((long)pixel.b));
}

void Matrix::setPixelColor(byte x, byte y, CRGB color) {
    if ( x < 0 || y < 0 || x > _width - 1 || y > _height - 1 ) {
        return;
    }
    uint16_t idx = getPixelIndex(x, y);
    _leds[idx] = color;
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
