#include "CpuScreen.h"

#include <math.h>

namespace {
    const uint16_t BG = ST7789::rgb(5, 8, 18);
    const uint16_t WHITE = ST7789::rgb(240, 245, 255);
    const uint16_t GREEN = ST7789::rgb(0, 230, 140);
    const uint16_t BLUE = ST7789::rgb(30, 150, 255);
    const uint16_t GRAY = ST7789::rgb(130, 145, 165);
    const uint16_t TRACK = ST7789::rgb(30, 45, 60);
    const uint16_t ORANGE = ST7789::rgb(255, 170, 50);
}

void CpuScreen::drawArc(
    ST7789& display,
    int cx, int cy, int radius,
    float startAngle, float endAngle,
    uint16_t color
) {
    const int segments = 64;

    float previousAngle = startAngle;

    int previousX = cx + radius * cosf(previousAngle);
    int previousY = cy + radius * sinf(previousAngle);

    for (int i = 1; i <= segments; i++) {
        float t = (float)i / segments;
        float angle = startAngle + (endAngle - startAngle) * t;

        int x = cx + radius * cosf(angle);
        int y = cy + radius * sinf(angle);

        display.drawLine(
            previousX, previousY,
            x, y,
            color
        );

        previousX = x;
        previousY = y;
    }
}

void CpuScreen::drawGauge(ST7789& display, float value) {
    const int cx = 120;
    const int cy = 91;
    const int radius = 55;

    value = constrain(value, 0.0f, 100.0f);

    const float start = -PI / 2.0f;
    const float fullCircle = 2.0f * PI;

    drawArc(
        display,
        cx, cy, radius,
        start,
        start + fullCircle,
        TRACK
    );

    uint16_t color = GREEN;

    if (value >= 80.0f) {
        color = ORANGE;
    }

    if (value >= 95.0f) {
        color = ST7789::rgb(255, 65, 80);
    }

    if (value > 0.5f) {
        drawArc(
            display,
            cx, cy, radius,
            start,
            start + fullCircle * value / 100.0f,
            color
        );
    }

    char valueText[12];
    snprintf(valueText, sizeof(valueText), "%.0f%%", value);

    // Centered approximately for the 5x7 font at scale 3.
    display.drawText(
        87, 80,
        valueText,
        WHITE, BG, 3
    );

    display.drawText(
        99, 112,
        "CPU LOAD",
        GRAY, BG
    );
}

void CpuScreen::draw(ST7789& display, const MonitorStats& stats) {
    display.fillScreen(BG);

    // Header
    display.drawText(12, 10, "MAC MINI", WHITE, BG, 2);
    display.drawText(12, 32, "CPU PERFORMANCE", GRAY, BG);

    // Main gauge
    drawGauge(display, stats.cpuUsage);

    // Divider
    display.drawLine(12, 155, 228, 155, TRACK);

    // Cluster frequencies
    display.drawText(12, 166, "P-CLUSTER", GRAY, BG);
    display.drawText(130, 166, "E-CLUSTER", GRAY, BG);

    char pFreq[20];
    char eFreq[20];

    snprintf(pFreq, sizeof(pFreq), "%d MHz", stats.pFrequencyMHz);
    snprintf(eFreq, sizeof(eFreq), "%d MHz", stats.eFrequencyMHz);

    display.drawText(12, 181, pFreq, GREEN, BG, 2);
    display.drawText(130, 181, eFreq, BLUE, BG, 2);

    // Power consumption
    display.drawText(12, 211, "CPU POWER", GRAY, BG);

    char powerText[20];
    snprintf(powerText, sizeof(powerText), "%d mW", stats.cpuPowerMW);

    display.drawText(130, 211, powerText, WHITE, BG);

    // Thermal pressure is shown on the next screen.
}
