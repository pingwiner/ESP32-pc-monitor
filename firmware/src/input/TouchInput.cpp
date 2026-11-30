#include "TouchInput.h"

void TouchInput::begin() {
    const int samples = 32;
    uint32_t sum = 0;

    delay(100);

    for (int i = 0; i < samples; i++) {
        sum += touchRead(PIN);
        delay(20);
    }

    baseline = sum / samples;

    // Lower readings mean that the sensor is touched.
    pressThreshold = baseline - 13;
    releaseThreshold = baseline - 7;

    pressed = false;
    lastPressTime = 0;

    Serial.printf(
        "Touch baseline: %u, press: %u, release: %u\n",
        baseline,
        pressThreshold,
        releaseThreshold
    );
}

bool TouchInput::wasPressed() {
    uint16_t value = touchRead(PIN);
    uint32_t now = millis();

    if (!pressed) {
        if (value < pressThreshold &&
            now - lastPressTime >= DEBOUNCE_MS) {

            pressed = true;
            lastPressTime = now;

            Serial.printf("TOUCH DOWN: %u\n", value);
            return true;
        }
    } else {
        if (value > releaseThreshold) {
            pressed = false;
            Serial.printf("TOUCH RELEASE: %u\n", value);
        }
    }

    return false;
}
