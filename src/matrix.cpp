#include "matrix.h"

Matrix::Matrix(byte matrix_width, byte matrix_height, MatrixConnection matrix_connection, byte matrix_type)
    : m_width_(matrix_width), m_height_(matrix_height), m_connection_(matrix_connection), m_type_(matrix_type)
{
    pixels_count_ = m_width_ * m_height_;
    leds_ = new CRGB[pixels_count_];

    // initialize noize effects
    byte noise_size = max(m_width_, m_height_);
    noise_ = new byte *[noise_size];
    for (int i = 0; i < noise_size; i++)
    {
        noise_[i] = new byte[noise_size];
    }

    // ball routine вынести отсюда
    for (byte i = 0; i < 2; i++)
    {
        coord_b_[i] = m_width_ / 2 * 10;
        vector_b_[i] = random(8, 12);
        ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
    }
    //-----------------------------

    // balls routine
    for (byte j = 0; j < kBallsAmount; j++)
    {
        int sign;

        coord[j][0] = m_width_ / 2 * 10;
        random(0, 2) ? sign = 1 : sign = -1;
        vector_[j][0] = random(4, 15) * sign;
        coord[j][1] = m_height_ / 2 * 10;
        random(0, 2) ? sign = 1 : sign = -1;
        vector_[j][1] = random(4, 15) * sign;
        ball_colors_[j] = CHSV(random(0, 9) * 28, 255, 255);
    }
    //------------------------------------------

    // fire
    line_ = new unsigned char[m_width_];
    for (byte x = 0; x < m_width_; x++)
    {
        line_[x] = random(64, 255);
    }
    memset(matrix_value_, 0, sizeof(matrix_value_));
    //------------------------------------------
}

void Matrix::setup()
{
    FastLED.addLeds<WS2812, LED_PIN, COLOR_ORDER>(leds_, pixels_count_).setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(200);
    FastLED.clear();
    FastLED.show();

    randomSeed(analogRead(0) + analogRead(1));
}

void Matrix::ballRoutine()
{
    if (_timer.isTick())
    {
        for (byte i = 0; i < 2; i++)
        {
            coord_b_[i] += vector_b_[i];
            if (coord_b_[i] < 0)
            {
                coord_b_[i] = 0;
                vector_b_[i] = -vector_b_[i];
                if (is_random_ball_color)
                {
                    ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
                }
                // vector_b_[i] += random(0, 6) - 3;
            }
        }

        if (coord_b_[0] > (m_width_ - ball_size) * 10)
        {
            coord_b_[0] = (m_width_ - ball_size) * 10;
            vector_b_[0] = -vector_b_[0];
            if (is_random_ball_color)
            {
                ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
            }
            // vector_b_[0] += random(0, 6) - 3;
        }
        if (coord_b_[1] > (m_height_ - ball_size) * 10)
        {
            coord_b_[1] = (m_height_ - ball_size) * 10;
            vector_b_[1] = -vector_b_[1];
            if (is_random_ball_color)
            {
                ball_color_ = CHSV(random(0, 9) * 28, 255, 255);
            }
            // vector_b_[1] += random(0, 6) - 3;
        }
        FastLED.clear();
        for (byte i = 0; i < ball_size; i++)
        {
            for (byte j = 0; j < ball_size; j++)
            {
                setPixelColor(coord_b_[0] / 10 + i, coord_b_[1] / 10 + j, ball_color_);
            }
        }
        FastLED.show();
    }
}

void Matrix::ballsRoutine()
{
    if (_timer.isTick())
    {
        if (!ball_track_)
        {
            FastLED.clear();
        }
        else
        {
            fade(track_step_);
        }

        for (byte j = 0; j < kBallsAmount; j++)
        {
            if (draw_walls_)
            {
                CRGB c = getPixelColor(coord[j][0] / 10 + 1, coord[j][1] / 10);
                if (operator==(c, global_color_) /* && vector[j][0] > 0*/)
                {
                    vector_[j][0] = -vector_[j][0];
                }
                c = getPixelColor(coord[j][0] / 10 - 1, coord[j][1] / 10);
                if (operator==(c, global_color_) /* && vector[j][0] < 0*/)
                {
                    vector_[j][0] = -vector_[j][0];
                }
                c = getPixelColor(coord[j][0] / 10, coord[j][1] / 10 + 1);
                if (operator==(c, global_color_) /* && vector[j][1] > 0*/)
                {
                    vector_[j][1] = -vector_[j][1];
                }
                c = getPixelColor(coord[j][0] / 10, coord[j][1] / 10 - 1);
                if (operator==(c, global_color_) /* && vector[j][1] < 0*/)
                {
                    vector_[j][1] = -vector_[j][1];
                }
            }

            // движение шариков
            for (byte i = 0; i < 2; i++)
            {
                coord[j][i] += vector_[j][i];
                if (coord[j][i] < 0)
                {
                    coord[j][i] = 0;
                    vector_[j][i] = -vector_[j][i];
                }
            }

            if (coord[j][0] > (m_width_ - 1) * 10)
            {
                coord[j][0] = (m_width_ - 1) * 10;
                vector_[j][0] = -vector_[j][0];
            }

            if (coord[j][1] > (m_height_ - 1) * 10)
            {
                coord[j][1] = (m_height_ - 1) * 10;
                vector_[j][1] = -vector_[j][1];
            }

            setPixelColor(coord[j][0] / 10, coord[j][1] / 10, ball_colors_[j]);
        }

        FastLED.show();
    }
}

void Matrix::clock(DateTime dt, CRGB color)
{
    _timer.setInterval(1000);

    if (_timer.isTick())
    {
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

void Matrix::cloudNoise()
{
    if (_timer.isTick())
    {
        drawNoise(CloudColors_p, 30, 0);
        FastLED.show();
    }
}

void Matrix::colorFlash()
{
    // byte dense = 3;           // плотность конфетти
    // byte bright_step = 70;    // шаг уменьшения яркости
    if (_timer.isTick())
    {
        for (byte i = 0; i < 3; i++)
        {
            int ln = random(0, pixels_count_);

            if (operator==(getPixelColor(ln), CRGB::Black))
            {
                setPixelColor(ln, CHSV(random(0, 255), 255, 255));
            }
        }

        fade(70);

        FastLED.show();
    }
}

void Matrix::fireRoutine()
{
    if (_timer.isTick())
    {
        if (pcnt_ >= 100)
        {
            for (byte y = m_height_ - 1; y > 0; y--)
            {
                for (byte x = 0; x < m_width_; x++)
                {
                    byte new_x = x;
                    if (x > 15)
                    {
                        new_x = x - 15;
                    }
                    if (y > 7)
                    {
                        continue;
                    }
                    matrix_value_[y][new_x] = matrix_value_[y - 1][new_x];
                }
            }

            for (byte x = 0; x < m_width_; x++)
            {
                byte new_x = x;
                if (x > 15)
                {
                    new_x = x - 15;
                }
                matrix_value_[0][new_x] = line_[new_x];
            }

            for (byte x = 0; x < m_width_; x++)
            {
                line_[x] = random(64, 255);
            }

            pcnt_ = 0;
        }

        int nextv;

        // each row interpolates with the one before it
        for (unsigned char y = m_height_ - 1; y > 0; y--)
        {
            for (unsigned char x = 0; x < m_width_; x++)
            {
                byte new_x = x;
                if (x > 15)
                {
                    new_x = x - 15;
                }
                if (y < 8)
                {
                    nextv = (((100.0 - pcnt_) * matrix_value_[y][new_x] + pcnt_ * matrix_value_[y - 1][new_x]) / 100.0) - pgm_read_byte(&(kValueMask[y][new_x]));

                    CRGB color = CHSV(
                        hue_add + pgm_read_byte(&(kHueMask[y][new_x])), // H
                        255,                                            // S
                        (byte)max(0, nextv)                             // V
                    );

                    setPixelColor(x, y, color);
                }
                else if (y == 8 && sparkles)
                {
                    if (random(0, 20) == 0 && operator!=(getPixelColor(x, y - 1), CRGB::Black))
                    {
                        CRGB c = getPixelColor(x, y - 1);
                        setPixelColor(x, y, c);
                    }
                    else
                    {
                        setPixelColor(x, y, CRGB::Black);
                    }
                }
                else if (sparkles)
                {
                    // старая версия для яркости
                    CRGB c = getPixelColor(x, y - 1);
                    if (operator>(c, CRGB::Black))
                    {
                        setPixelColor(x, y, c);
                    }
                    else
                    {
                        setPixelColor(x, y, CRGB::Black);
                    }
                }
            }
        }

        // first row interpolates with the "next" line
        for (unsigned char x = 0; x < m_width_; x++)
        {
            byte new_x = x;
            if (x > 15)
                new_x = x - 15;
            CRGB color = CHSV(
                hue_add + pgm_read_byte(&(kHueMask[0][new_x])),                                    // H
                255,                                                                               // S
                (byte)(((100.0 - pcnt_) * matrix_value_[0][new_x] + pcnt_ * line_[new_x]) / 100.0) // V
            );
            setPixelColor(new_x, 0, color);
        }

        pcnt_ += 30;

        FastLED.show();
    }
}

void Matrix::firework()
{
    byte x = random8(m_width_);
    byte y = random8(m_height_);

    float l_top = sqrtf(sq(x) + sq(m_height_ - y));
    float l_bottom = sqrtf(sq(x) + sq(y));
    float r_top = sqrtf(sq(m_width_ - x) + sq(m_height_ - y));
    float r_bottom = sqrtf(sq(m_width_ - x) + sq(y));

    byte max_radius = byte(max(max(l_top, l_bottom), max(r_top, r_bottom)));
    byte cur_radius = 1;
    byte hue = 0;

    while (cur_radius < max_radius)
    {
        if (_timer.isTick())
        {
            hue += 3;
            FastLED.clear();
            drawCircle(x, y, cur_radius, CHSV((byte)(hue + cur_radius * float(255 / m_width_)), 255, 255));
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

void Matrix::flag()
{
    int rowsInGroup = m_height_ / 3;
    for (int i = 0; i < m_height_; i++)
    {
        int group = i / rowsInGroup;
        CRGB color = CRGB::Black;
        if (group == 0 || group == 2)
        {
            color = CRGB::White;
        }
        else if (group == 1)
        {
            color = CRGB::Red;
        }

        for (int j = 0; j < m_width_; j++)
        {
            setPixelColor(j, i, color);
        }
    }
    FastLED.show();
}

void Matrix::forestNoise()
{
    if (_timer.isTick())
    {
        drawNoise(ForestColors_p, 120, 0);
        FastLED.show();
    }
}

void Matrix::lavaNoise()
{
    if (_timer.isTick())
    {
        drawNoise(LavaColors_p, 50, 0);
        FastLED.show();
    }
}

void Matrix::madnessNoise()
{
    if (_timer.isTick())
    {
        byte max_dimension = max(m_width_, m_height_);
        byte scale = 100;

        for (int i = 0; i < max_dimension; i++)
        {
            int ioffset = scale * i;

            for (int j = 0; j < max_dimension; j++)
            {
                int joffset = scale * j;
                noise_[i][j] = inoise8(noise_x_ + ioffset, noise_y_ + joffset, noise_z_);
            }
        }

        noise_z_ += noise_speed_;
        FastLED.clear();

        for (int i = 0; i < m_width_; i++)
        {
            for (int j = 0; j < m_height_; j++)
            {
                setPixelColor(i, j, CHSV(noise_[j][i], 255, noise_[i][j]));
                // You can also explore other ways to constrain the hue used, like below
                // setPixelColor(i, j, CHSV(ihue + (_noise[j][i]>>2),255,noise[i][j]));
            }
        }

        FastLED.show();

        ihue_ += 1;
    }
}

void Matrix::matrixRoutine()
{
    if (_timer.isTick())
    {
        CRGB matrix_color = CRGB::White; // for green matrix use CRGB::Lime
        for (byte x = 0; x < m_width_; x++)
        {
            CRGB c = getPixelColor(x, m_height_ - 1);
            if (operator==(c, CRGB::Black))
            {
                setPixelColor(x, m_height_ - 1, operator*(matrix_color, (random(0, 10) == 0)));
            }
            else if (operator<(c, 0xCCFFFF))
            {
                setPixelColor(x, m_height_ - 1, CRGB::Black);
            }
            else
            {
                setPixelColor(x, m_height_ - 1, operator-(c, 0xDD0000));
            }
        }

        for (byte x = 0; x < m_width_; x++)
        {
            for (byte y = 0; y < m_height_ - 1; y++)
            {
                CRGB c = getPixelColor(x, y + 1);
                setPixelColor(x, y, c);
            }
        }

        FastLED.show();
    }
}

void Matrix::oceanNoise()
{
    if (_timer.isTick())
    {
        drawNoise(OceanColors_p, 90, 0);
        FastLED.show();
    }
}

void Matrix::plasmaNoise()
{
    if (_timer.isTick())
    {
        drawNoise(PartyColors_p, 30, 1);
        FastLED.show();
    }
}

void Matrix::rainbowDiagonalRoutine()
{
    if (_timer.isTick())
    {
        FastLED.clear();
        ihue_ += 3;

        for (byte i = 0; i < m_width_; i++)
        {
            for (byte j = 0; j < m_height_; j++)
            {
                setPixelColor(i, j, CHSV((byte)(ihue_ + (float)(m_width_ / m_height_ * i + j) * (float)(255 / max(m_width_, m_height_))), 255, 255));
            }
        }
        FastLED.show();
    }
}

void Matrix::rainbowNoise()
{
    _timer.setInterval(100);
    if (_timer.isTick())
    {
        drawNoise(RainbowColors_p, 30, 1);
        FastLED.show();
    }
}

void Matrix::rainbowRoutine()
{
    if (_timer.isTick())
    {
        ihue_ += 3;

        for (byte i = 0; i < m_width_; i++)
        {
            for (byte j = 0; j < m_height_; j++)
            {
                setPixelColor(i, j, CHSV((byte)(ihue_ + i * float(255 / m_width_)), 255, 255));
            }
        }
        FastLED.show();
    }
}

void Matrix::rainbowStripeNoise()
{
    if (_timer.isTick())
    {
        drawNoise(RainbowStripeColors_p, 20, 1);
        FastLED.show();
    }
}

void Matrix::runningText(String text, uint32_t color)
{
    int8_t offset = m_width_;
    bool isFullText = false;

    while (!isFullText)
    {
        if (_timer.isTick())
        {
            FastLED.clear();

            byte i = 0, j = 0;

            while (text[i] != '\0')
            {
                if ((byte)text[i] > 191)
                {
                    i++;
                }
                else
                {
                    drawLetter(j, text[i], offset + j * (kLetterWidht + 1), color); // LETTER_WIDHT + 1  - means letter plus empty line
                    i++;
                    j++;
                }
            }

            isFullText = false;
            offset--;
            if (offset < -j * (kLetterWidht + 1))
            {
                offset = m_width_ + 3;
                isFullText = true;
            }

            FastLED.show();
        }
    }
}

void Matrix::snowfall()
{
    if (_timer.isTick())
    {
        for (byte x = 0; x < m_width_; x++)
        {
            for (byte y = 0; y < m_height_ - 1; y++)
            {
                CRGB c = getPixelColor(x, y + 1);
                setPixelColor(x, y, c);
            }
        }

        for (byte x = 0; x < m_width_; x++)
        {
            CRGB c = getPixelColor(x, m_height_ - 2);
            byte snow_dense = 10; // плотность снега

            if (operator==(c, CRGB::Black) && (random(0, snow_dense) == 0))
            {
                setPixelColor(x, m_height_ - 1, 0xE0FFFF - 0x101010 * random(0, 4));
            }
            else
            {
                setPixelColor(x, m_height_ - 1, CRGB::Black);
            }
        }

        FastLED.show();
    }
}

void Matrix::starfallRoutine()
{
    byte tail_step = 100;  // длина хвоста кометы
    byte saturation = 200; // насыщенность кометы (от 0 до 255)
    byte star_dense = 60;  // количество (шанс появления) комет

    if (_timer.isTick())
    {
        for (byte i = m_height_ / 2; i < m_height_; i++)
        {
            if (operator==(getPixelColor(0, i), CRGB::Black) && (random(0, star_dense) == 0) && operator==(getPixelColor(0, i + 1), CRGB::Black) && operator==(getPixelColor(0, i - 1), CRGB::Black))
            {
                setPixelColor(0, i, CHSV(random(0, 200), saturation, 255));
            }
        }

        for (byte i = 0; i < m_width_ / 2; i++)
        {
            if (operator==(getPixelColor(i, m_height_ - 1), CRGB::Black) && (random(0, star_dense) == 0) && operator==(getPixelColor(i + 1, m_height_ - 1), CRGB::Black) && operator==(getPixelColor(i - 1, m_height_ - 1), CRGB::Black))
            {
                setPixelColor(i, m_height_ - 1, CHSV(random(0, 200), saturation, 255));
            }
        }

        for (byte y = 0; y < m_height_ - 1; y++)
        {
            for (byte x = m_width_ - 1; x > 0; x--)
            {
                CRGB c = getPixelColor(x - 1, y + 1);
                setPixelColor(x, y, c);
            }
        }

        for (byte i = m_height_ / 2; i < m_height_; i++)
        {
            fadePixel(0, i, tail_step);
        }

        for (byte i = 0; i < m_width_ / 2; i++)
        {
            fadePixel(i, m_height_ - 1, tail_step);
        }

        FastLED.show();
    }
}

void Matrix::zebraNoise()
{
    if (_timer.isTick())
    {
        CRGBPalette16 p = PartyColors_p;
        fill_solid(p, 16, CRGB::Black);
        p[0] = CRGB::White;
        p[4] = CRGB::White;
        p[8] = CRGB::White;
        p[12] = CRGB::White;
        // FastLED.clear();
        drawNoise(p, 30, 1);
        FastLED.show();
    }
}

byte Matrix::getLetter(byte font, byte row)
{
    font = font - '0' + 16;

    if (font <= 90)
    {
        return pgm_read_byte(&(kFontHEX[font][row]));
    }
    else if (font >= 112 && font <= 159)
    {
        return pgm_read_byte(&(kFontHEX[font - 17][row]));
    }
    else if (font >= 96 && font <= 111)
    {
        return pgm_read_byte(&(kFontHEX[font + 47][row]));
    }

    return 0;
}

void Matrix::drawCircle(byte x0, byte y0, byte r, CRGB c)
{
    int8_t x = 0;
    int8_t y = r;
    int8_t delta = 1 - 2 * r;

    while (y >= 0)
    {
        if ((x0 + x < m_width_) && (y0 + y < m_height_))
        {
            setPixelColor(x0 + x, y0 + y, c);
        }

        if ((x0 + x < m_width_) && (y0 - y >= 0))
        {
            setPixelColor(x0 + x, y0 - y, c);
        }

        if ((x0 - x >= 0) && (y0 + y < m_height_))
        {
            setPixelColor(x0 - x, y0 + y, c);
        }

        if ((x0 - x >= 0) && (y0 - y >= 0))
        {
            setPixelColor(x0 - x, y0 - y, c);
        }

        int8_t error = 2 * (delta + y) - 1;

        if ((delta < 0) && (error <= 0))
        {
            x += 1;
            delta += (2 * x + 1);
            continue;
        }
        if ((delta > 0) && (error > 0))
        {
            y -= 1;
            delta -= (2 * y + 1);
            continue;
        }
        x += 1;
        delta += (2 * (x - y));
        y -= 1;
    }
}

void Matrix::drawDigit3x5(byte digit, byte x, byte y, CRGB color)
{
    if (digit > 9)
    {
        return;
    }

    for (byte i = 0; i < 3; i++)
    {
        byte thisByte = pgm_read_byte(&(kFont3x5[digit][i]));

        for (byte j = 0; j < 5; j++)
        {
            if (i + x > m_width_ || j + y > m_height_)
            {
                continue;
            }

            if (thisByte & (1 << j))
            {
                setPixelColor(i + x, j + y, color);
            }
        }
    }
}

void Matrix::drawLetter(byte index, byte letter, int16_t offset, uint32_t color)
{
    int8_t start_pos = 0, finish_pos = kLetterWidht;
    CRGB letterColor;

    if (color == 1)
    {
        letterColor = CHSV(byte(offset * 10), 255, 255);
    }
    else if (color == 2)
    {
        letterColor = CHSV(byte(index * 30), 255, 255);
    }
    else
    {
        letterColor = color;
    }

    if (offset < -kLetterWidht || offset > m_width_)
    {
        return;
    }

    if (offset < 0)
    {
        start_pos = -offset;
    }

    if (offset > (m_width_ - kLetterWidht))
    {
        finish_pos = m_width_ - offset;
    }

    for (byte i = start_pos; i < finish_pos; i++)
    {
        int thisByte;

        if (mirror_vertically_)
        {
            thisByte = getLetter((byte)letter, kLetterWidht - 1 - i);
        }
        else
        {
            thisByte = getLetter((byte)letter, i);
        }

        for (byte j = 0; j < kLetterHeight; j++)
        {
            boolean thisBit;

            if (mirror_horizontally_)
            {
                thisBit = thisByte & (1 << j);
            }
            else
            {
                thisBit = thisByte & (1 << (kLetterHeight - 1 - j));
            }

            // рисуем столбец (i - горизонтальная позиция, j - вертикальная)
            if (text_direction_)
            {
                if (thisBit)
                {
                    setPixelColor(offset + i, text_height_ + j, letterColor);
                }
                else
                {
                    setPixelColor(offset + i, text_height_ + j, 0x000000);
                }
            }
            else
            {
                if (thisBit)
                {
                    setPixelColor(i, offset + text_height_ + j, letterColor);
                }
                else
                {
                    setPixelColor(i, offset + text_height_ + j, 0x000000);
                }
            }
        }
    }
}

void Matrix::drawNoise(CRGBPalette16 colorPalette, uint16_t noiseScale, byte colorLoop)
{
    byte dataSmoothing = 0;
    byte maxDimension = max(m_width_, m_height_);

    if (noise_speed_ < 50)
    {
        dataSmoothing = 200 - (noise_speed_ * 4);
    }

    for (int i = 0; i < maxDimension; i++)
    {
        int ioffset = noiseScale * i;

        for (int j = 0; j < maxDimension; j++)
        {
            int joffset = noiseScale * j;
            byte data = inoise8(noise_x_ + ioffset, noise_y_ + joffset, noise_z_);

            data = qsub8(data, 16);
            data = qadd8(data, scale8(data, 39));

            if (dataSmoothing)
            {
                byte olddata = noise_[i][j];
                byte newdata = scale8(olddata, dataSmoothing) + scale8(data, 256 - dataSmoothing);
                data = newdata;
            }

            noise_[i][j] = data;
        }
    }

    noise_z_ += noise_speed_;

    // apply slow drift to X and Y, just for visual variation.
    noise_x_ += noise_speed_ / 8;
    noise_y_ -= noise_speed_ / 16;

    for (int i = 0; i < m_width_; i++)
    {
        for (int j = 0; j < m_height_; j++)
        {
            byte index = noise_[j][i];
            byte bri = noise_[i][j];

            // if this palette is a 'loop', add a slowly-changing base value
            if (colorLoop)
            {
                index += ihue_;
            }

            // brighten up, as the color palette itself often contains the
            // light/dark dynamic range desired
            if (bri > 127)
            {
                bri = 255;
            }
            else
            {
                bri = dim8_raw(bri * 2);
            }

            CRGB color = ColorFromPalette(colorPalette, index, bri);

            setPixelColor(i, j, color);
        }
    }

    ihue_ += 1;
}

CRGB Matrix::getPixelColor(byte x, byte y)
{
    if (x < 0 || y < 0 || x > m_width_ - 1 || y > m_height_ - 1)
    {
        return CRGB::Black;
    }
    uint16_t idx = getPixelIndex(x, y);

    return getPixelColor(idx);
}

CRGB Matrix::getPixelColor(uint16_t idx)
{
    if (idx < 0 || idx > pixels_count_ - 1)
    {
        return CRGB::Black;
    }

    return leds_[idx];
}

void Matrix::setPixelColor(byte x, byte y, CRGB color)
{
    if (x < 0 || y < 0 || x > m_width_ - 1 || y > m_height_ - 1)
    {
        return;
    }
    uint16_t idx = getPixelIndex(x, y);

    setPixelColor(idx, color);
}

void Matrix::setPixelColor(uint16_t idx, CRGB color)
{
    if (idx < 0 || idx > pixels_count_ - 1)
    {
        return;
    }

    leds_[idx] = color;
}

uint16_t Matrix::getPixelIndex(byte x, byte y)
{
    byte _x;
    byte _y;
    byte _w;
    switch (m_connection_)
    {
    case kLbr:
        _w = m_width_;
        _x = x;
        _y = y;
        break;
    case kLbu:
        _w = m_height_;
        _x = y;
        _y = x;
        break;
    case kLtr:
        _w = m_width_;
        _x = x;
        _y = (m_height_ - y - 1);
        break;
    case lLtd:
        _w = m_height_;
        _x = (m_height_ - y - 1);
        _y = x;
        break;
    case kRtl:
        _w = m_width_;
        _x = (m_width_ - x - 1);
        _y = (m_height_ - y - 1);
        break;
    case kRtd:
        _w = m_height_;
        _x = (m_height_ - y - 1);
        _y = (m_width_ - x - 1);
        break;
    case kRbl:
        _w = m_width_;
        _x = (m_width_ - x - 1);
        _y = y;
        break;
    case kRbu:
        _w = m_height_;
        _x = y;
        _y = (m_width_ - x - 1);
        break;
    default:
        _w = m_width_;
        _x = x;
        _y = y;
        break;
    }

    if (_y % 2 == 0 || m_type_ == 1)
    {
        return (_y * _w + _x);
    }
    return (_y * _w + _w - _x - 1);
}

void Matrix::fade(byte step)
{
    for (uint16_t i = 0; i < pixels_count_; i++)
    {
        CRGB pixel_color = getPixelColor(i);
        if (operator==(pixel_color, CRGB::Black))
        {
            continue;
        }

        if (pixel_color.red >= 30 || pixel_color.green >= 30 || pixel_color.b >= 30)
        {
            leds_[i].fadeToBlackBy(step);
        }
        else
        {
            setPixelColor(i, CRGB::Black);
        }
    }
}

void Matrix::fadePixel(byte x, byte y, byte step)
{
    uint16_t idx = getPixelIndex(x, y);

    CRGB pixel_color = getPixelColor(idx);
    if (operator==(pixel_color, CRGB::Black))
    {
        return;
    }

    if (pixel_color.red >= 30 || pixel_color.green >= 30 || pixel_color.b >= 30)
    {
        leds_[idx].fadeToBlackBy(step);
    }
    else
    {
        setPixelColor(idx, CRGB::Black);
    }
}

void Matrix::clear()
{
    FastLED.clear();
}
