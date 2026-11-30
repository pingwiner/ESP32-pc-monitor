#pragma once

#include <Arduino.h>
#include <SPI.h>

class ST7789 {
public:
    static constexpr int16_t WIDTH = 240;
    static constexpr int16_t HEIGHT = 240;

    ST7789();

    void begin();
    void setRotation(uint8_t rotation);

    void fillScreen(uint16_t color);
    void drawPixel(int16_t x, int16_t y, uint16_t color);
    void fillRect(int16_t x, int16_t y,
                  int16_t w, int16_t h, uint16_t color);
    void drawRect(int16_t x, int16_t y,
                  int16_t w, int16_t h, uint16_t color);

    void drawChar(int16_t x, int16_t y, char c,
                  uint16_t color, uint16_t bg,
                  uint8_t scale = 1);
    void drawText(int16_t x, int16_t y, const char* text,
                  uint16_t color, uint16_t bg,
                  uint8_t scale = 1);
	void drawLine(int16_t x0, int16_t y0,
                  int16_t x1, int16_t y1,
                  uint16_t color);

	void drawRGB565Line(
	    int16_t x,
	    int16_t y,
	    const uint16_t* pixels,
	    uint16_t count
	);

	void drawRGB565Area(
	    int16_t x,
	    int16_t y,
	    uint16_t width,
	    uint16_t height,
	    const uint16_t* pixels
	);

    static uint16_t rgb(uint8_t r, uint8_t g, uint8_t b);


private:
    static constexpr int PIN_POWER = 21;
    static constexpr int PIN_BL = 19;
    static constexpr int PIN_CS = 15;
    static constexpr int PIN_DC = 2;

    SPIClass spi;

    uint8_t rotation = 0;

    void command(uint8_t cmd);
    void data(uint8_t value);
    void commandData(uint8_t cmd, const uint8_t* data, size_t len);

    void setAddressWindow(uint16_t x0, uint16_t y0,
                          uint16_t x1, uint16_t y1);
    void writeColor(uint16_t color, uint32_t count);
};
