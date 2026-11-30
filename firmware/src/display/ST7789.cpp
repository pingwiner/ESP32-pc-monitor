#include "ST7789.h"
#include <ctype.h>


ST7789::ST7789() : spi(VSPI) {}

void ST7789::command(uint8_t cmd) {
    digitalWrite(PIN_CS, LOW);
    digitalWrite(PIN_DC, LOW);
    spi.transfer(cmd);
    digitalWrite(PIN_CS, HIGH);
}

void ST7789::data(uint8_t value) {
    digitalWrite(PIN_CS, LOW);
    digitalWrite(PIN_DC, HIGH);
    spi.transfer(value);
    digitalWrite(PIN_CS, HIGH);
}

void ST7789::commandData(uint8_t cmd,
                         const uint8_t* values,
                         size_t len) {
    digitalWrite(PIN_CS, LOW);
    digitalWrite(PIN_DC, LOW);
    spi.transfer(cmd);

    digitalWrite(PIN_DC, HIGH);

    for (size_t i = 0; i < len; i++) {
        spi.transfer(values[i]);
    }

    digitalWrite(PIN_CS, HIGH);
}

void ST7789::begin() {
    pinMode(PIN_POWER, OUTPUT);
    digitalWrite(PIN_POWER, LOW);

    delay(20);

    pinMode(PIN_BL, OUTPUT);
    digitalWrite(PIN_BL, LOW);

    pinMode(PIN_CS, OUTPUT);
    digitalWrite(PIN_CS, HIGH);

    pinMode(PIN_DC, OUTPUT);
    digitalWrite(PIN_DC, HIGH);

    // GPIO22 is an unused MISO route.
    // This avoids the GPIO19 backlight conflict in Arduino Core 2.0.14.
    spi.begin(14, 22, 13, -1);

    spi.beginTransaction(
        SPISettings(20000000, MSBFIRST, SPI_MODE3)
    );

    command(0x01);
    delay(150);

    command(0x11);
    delay(120);

    command(0x13);

    const uint8_t madctl[] = {0x08};
    commandData(0x36, madctl, 1);

    const uint8_t b6[] = {0x0A, 0x82};
    commandData(0xB6, b6, 2);

    const uint8_t ramctrl[] = {0x00, 0xE0};
    commandData(0xB0, ramctrl, 2);

    const uint8_t colmod[] = {0x55};
    commandData(0x3A, colmod, 1);
    delay(10);

    const uint8_t b2[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
    commandData(0xB2, b2, 5);

    const uint8_t b7[] = {0x35};
    commandData(0xB7, b7, 1);

    const uint8_t bb[] = {0x28};
    commandData(0xBB, bb, 1);

    const uint8_t c0[] = {0x0C};
    commandData(0xC0, c0, 1);

    const uint8_t c2[] = {0x01, 0xFF};
    commandData(0xC2, c2, 2);

    const uint8_t c3[] = {0x10};
    commandData(0xC3, c3, 1);

    const uint8_t c4[] = {0x20};
    commandData(0xC4, c4, 1);

    const uint8_t c6[] = {0x0F};
    commandData(0xC6, c6, 1);

    const uint8_t d0[] = {0xA4, 0xA1};
    commandData(0xD0, d0, 2);

    const uint8_t e0[] = {
        0xD0, 0, 2, 7, 0x0A, 0x28, 0x32,
        0x44, 0x42, 6, 0x0E, 0x12, 0x14, 0x17
    };
    commandData(0xE0, e0, sizeof(e0));

    const uint8_t e1[] = {
        0xD0, 0, 2, 7, 0x0A, 0x28, 0x31,
        0x54, 0x47, 0x0E, 0x1C, 0x17, 0x1B, 0x1E
    };
    commandData(0xE1, e1, sizeof(e1));

    command(0x21);

    setRotation(0);

    command(0x29);
    delay(120);
    spi.endTransaction();
}

void ST7789::setRotation(uint8_t value) {
    rotation = value & 3;

    // Preserve the known working MADCTL value for rotation 0.
    static const uint8_t values[] = {
        0x08, 0x68, 0xC8, 0xA8
    };

    commandData(0x36, &values[rotation], 1);
}

void ST7789::setAddressWindow(uint16_t x0, uint16_t y0,
                              uint16_t x1, uint16_t y1) {
    uint8_t columns[] = {
        static_cast<uint8_t>(x0 >> 8),
        static_cast<uint8_t>(x0),
        static_cast<uint8_t>(x1 >> 8),
        static_cast<uint8_t>(x1)
    };

    uint8_t rows[] = {
        static_cast<uint8_t>(y0 >> 8),
        static_cast<uint8_t>(y0),
        static_cast<uint8_t>(y1 >> 8),
        static_cast<uint8_t>(y1)
    };

    commandData(0x2A, columns, 4);
    commandData(0x2B, rows, 4);
    command(0x2C);
}

void ST7789::writeColor(uint16_t color, uint32_t count) {
    digitalWrite(PIN_CS, LOW);
    digitalWrite(PIN_DC, HIGH);

    uint8_t hi = color >> 8;
    uint8_t lo = color & 0xFF;

    while (count--) {
        spi.transfer(hi);
        spi.transfer(lo);
    }

    digitalWrite(PIN_CS, HIGH);
}

void ST7789::fillScreen(uint16_t color) {
    fillRect(0, 0, WIDTH, HEIGHT, color);
}

void ST7789::fillRect(int16_t x, int16_t y,
                      int16_t w, int16_t h, uint16_t color) {
    if (w <= 0 || h <= 0) return;

    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }

    if (x + w > WIDTH) w = WIDTH - x;
    if (y + h > HEIGHT) h = HEIGHT - y;

    if (w <= 0 || h <= 0) return;

    setAddressWindow(x, y, x + w - 1, y + h - 1);
    writeColor(color, static_cast<uint32_t>(w) * h);
}

void ST7789::drawPixel(int16_t x, int16_t y, uint16_t color) {
    if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) return;

    setAddressWindow(x, y, x, y);
    writeColor(color, 1);
}

void ST7789::drawRect(int16_t x, int16_t y,
                      int16_t w, int16_t h, uint16_t color) {
    fillRect(x, y, w, 1, color);
    fillRect(x, y + h - 1, w, 1, color);
    fillRect(x, y, 1, h, color);
    fillRect(x + w - 1, y, 1, h, color);
}

void ST7789::drawLine(int16_t x0, int16_t y0,
                      int16_t x1, int16_t y1,
                      uint16_t color) {
    int16_t dx = abs(x1 - x0);
    int16_t sx = x0 < x1 ? 1 : -1;
    int16_t dy = -abs(y1 - y0);
    int16_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;

    while (true) {
        drawPixel(x0, y0, color);

        if (x0 == x1 && y0 == y1) break;

        int16_t e2 = 2 * err;

        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }

        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void ST7789::drawRGB565Line(
    int16_t x,
    int16_t y,
    const uint16_t* pixels,
    uint16_t count
) {
    if (y < 0 || y >= HEIGHT || x < 0 ||
        x + count > WIDTH || count == 0) {
        return;
    }

    setAddressWindow(x, y, x + count - 1, y);

    digitalWrite(PIN_CS, LOW);
    digitalWrite(PIN_DC, HIGH);

    for (uint16_t i = 0; i < count; i++) {
        uint16_t color = pixels[i];

        spi.transfer(color >> 8);
        spi.transfer(color & 0xFF);
    }

    digitalWrite(PIN_CS, HIGH);
}

void ST7789::drawRGB565Area(
    int16_t x,
    int16_t y,
    uint16_t width,
    uint16_t height,
    const uint16_t* pixels
) {
    if (!pixels || width == 0 || height == 0) return;

    if (x < 0 || y < 0 ||
        x + width > WIDTH ||
        y + height > HEIGHT) {
        return;
    }

    spi.beginTransaction(
        SPISettings(20000000, MSBFIRST, SPI_MODE3)
    );

    setAddressWindow(
        x, y,
        x + width - 1,
        y + height - 1
    );

    digitalWrite(PIN_CS, LOW);
    digitalWrite(PIN_DC, HIGH);

    uint32_t count = (uint32_t)width * height;

    for (uint32_t i = 0; i < count; i++) {
        uint16_t color = pixels[i];

        spi.transfer(color >> 8);
        spi.transfer(color & 0xFF);
    }

    digitalWrite(PIN_CS, HIGH);

    spi.endTransaction();
}

uint16_t ST7789::rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) |
           ((g & 0xFC) << 3) |
           (b >> 3);
}

// 5x7 bitmap font: digits 0-9, uppercase A-Z and punctuation.
static const uint8_t font5x7[][5] = {
    // 0-9
    {0x3E,0x51,0x49,0x45,0x3E},
    {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},
    {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30},
    {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},
    {0x06,0x49,0x49,0x29,0x1E},

    // A-Z
    {0x7E,0x11,0x11,0x11,0x7E}, // A
    {0x7F,0x49,0x49,0x49,0x36}, // B
    {0x3E,0x41,0x41,0x41,0x22}, // C
    {0x7F,0x41,0x41,0x22,0x1C}, // D
    {0x7F,0x49,0x49,0x49,0x41}, // E
    {0x7F,0x09,0x09,0x09,0x01}, // F
    {0x3E,0x41,0x49,0x49,0x7A}, // G
    {0x7F,0x08,0x08,0x08,0x7F}, // H
    {0x00,0x41,0x7F,0x41,0x00}, // I
    {0x20,0x40,0x41,0x3F,0x01}, // J
    {0x7F,0x08,0x14,0x22,0x41}, // K
    {0x7F,0x40,0x40,0x40,0x40}, // L
    {0x7F,0x02,0x0C,0x02,0x7F}, // M
    {0x7F,0x04,0x08,0x10,0x7F}, // N
    {0x3E,0x41,0x41,0x41,0x3E}, // O
    {0x7F,0x09,0x09,0x09,0x06}, // P
    {0x3E,0x41,0x51,0x21,0x5E}, // Q
    {0x7F,0x09,0x19,0x29,0x46}, // R
    {0x46,0x49,0x49,0x49,0x31}, // S
    {0x01,0x01,0x7F,0x01,0x01}, // T
    {0x3F,0x40,0x40,0x40,0x3F}, // U
    {0x1F,0x20,0x40,0x20,0x1F}, // V
    {0x3F,0x40,0x38,0x40,0x3F}, // W
    {0x63,0x14,0x08,0x14,0x63}, // X
    {0x07,0x08,0x70,0x08,0x07}, // Y
    {0x61,0x51,0x49,0x45,0x43}, // Z

    // Punctuation: %, ., :, -, /, ?
    {0x63,0x13,0x08,0x64,0x63},
    {0x00,0x60,0x60,0x00,0x00},
    {0x00,0x36,0x36,0x00,0x00},
    {0x08,0x08,0x08,0x08,0x08},
    {0x20,0x10,0x08,0x04,0x02},
    {0x02,0x01,0x51,0x09,0x06}
};

void ST7789::drawChar(int16_t x, int16_t y, char c,
                      uint16_t color, uint16_t bg,
                      uint8_t scale) {
    if (scale == 0) return;

    c = toupper(static_cast<unsigned char>(c));

    int index = -1;

    if (c >= '0' && c <= '9') {
        index = c - '0';
    } else if (c >= 'A' && c <= 'Z') {
        index = 10 + c - 'A';
    } else {
        switch (c) {
            case '%': index = 36; break;
            case '.': index = 37; break;
            case ':': index = 38; break;
            case '-': index = 39; break;
            case '/': index = 40; break;
            case '?': index = 41; break;
            case ' ': break;
            default: index = 41; break;
        }
    }

    // Clear character cell.
    fillRect(x, y, 6 * scale, 8 * scale, bg);

    if (index < 0) return;

    const uint8_t* glyph = font5x7[index];

    for (uint8_t col = 0; col < 5; col++) {
        for (uint8_t row = 0; row < 7; row++) {
            if (glyph[col] & (1 << row)) {
                fillRect(
                    x + col * scale,
                    y + row * scale,
                    scale,
                    scale,
                    color
                );
            }
        }
    }
}

void ST7789::drawText(int16_t x, int16_t y, const char* text,
                      uint16_t color, uint16_t bg,
                      uint8_t scale) {
    while (*text) {
        drawChar(x, y, *text++, color, bg, scale);
        x += 6 * scale;
    }
}
