#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include "../../network/MonitorClient.h"

// "Claude buddy" screen: a small face that reacts to what Claude Code
// is doing, plus the current tool, project and session count.
class ClaudeScreen {
public:
    enum State : uint8_t { OFFLINE, IDLE, BUSY, ATTENTION, DONE };

    void begin(lv_obj_t* screen);
    void update(const MonitorStats::Claude& claude);
    void showOffline();

    // Bluetooth icon: lit while the Claude desktop app is connected
    void setBluetooth(bool connected);

    static State parseState(const String& state);

private:
    lv_obj_t* face = nullptr;
    lv_obj_t* eyes = nullptr;
    lv_obj_t* leftEye = nullptr;
    lv_obj_t* rightEye = nullptr;
    lv_obj_t* mouth = nullptr;
    lv_obj_t* sleepLabel = nullptr;
    lv_obj_t* bluetoothIcon = nullptr;

    lv_obj_t* statusLabel = nullptr;
    lv_obj_t* detailLabel = nullptr;
    lv_obj_t* footerLabel = nullptr;

    State current = OFFLINE;
    bool built = false;

    void applyState(State state);
    void setEyes(int height);
    void setMouth(int width, int height);

    static lv_color_t stateColor(State state);
    static void formatSince(int seconds, char* out, size_t size);

    static void lookAroundCb(void* obj, int32_t value);
    static void pulseCb(void* obj, int32_t value);
};
