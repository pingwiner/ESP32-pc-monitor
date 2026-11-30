#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include "ST7789.h"

class LVGLDisplay {
public:
    void begin(ST7789& display);
    void update();

private:
    static void flushCallback(
        lv_disp_drv_t* driver,
        const lv_area_t* area,
        lv_color_t* colorMap
    );

    static ST7789* display;
    static lv_disp_draw_buf_t drawBuffer;

    // Single partial buffer: 240 x 20 pixels
    static lv_color_t buffer1[240 * 20];

    unsigned long lastTick = 0;
};