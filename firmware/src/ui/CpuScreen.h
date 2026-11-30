#pragma once

#include "../display/ST7789.h"
#include "../network/MonitorClient.h"

class CpuScreen {
public:
    void draw(ST7789& display, const MonitorStats& stats);

private:
    void drawGauge(ST7789& display, float value);
    void drawArc(ST7789& display,
                 int cx, int cy, int radius,
                 float startAngle, float endAngle,
                 uint16_t color);
};
