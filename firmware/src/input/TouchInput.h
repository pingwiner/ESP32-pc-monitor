#pragma once

#include <Arduino.h>

class TouchInput {
public:
    void begin();
    bool wasPressed();

    uint16_t getBaseline() const {
        return baseline;
    }

private:
    static constexpr uint8_t PIN = 32;

    uint16_t baseline = 0;
    uint16_t pressThreshold = 0;
    uint16_t releaseThreshold = 0;

    bool pressed = false;
    uint32_t lastPressTime = 0;

    static constexpr uint32_t DEBOUNCE_MS = 250;
};
