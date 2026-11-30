#pragma once

#include <Arduino.h>
#include <lvgl.h>

#include "../network/MonitorClient.h"
#include "../input/TouchInput.h"
#include "dashboard/Dashboard.h"
#include "claude/ClaudeScreen.h"

// Owns the LVGL screens and switches between them with the touch sensor.
// The previous direct-draw version is kept as ScreenManager.*.bak.
class ScreenManager {
public:
    void begin();

    // Call every loop iteration: reads the touch sensor.
    void poll();

    // Call when fresh stats arrive (Claude Code status from the hooks).
    void update(const MonitorStats& stats);

    // Call when the Claude desktop app status changes (Bluetooth).
    void updateApp(const MonitorStats::Claude& app, bool connected);

    // Call when the server can't be reached.
    void showOffline();

private:
    enum Page : uint8_t {
        DASHBOARD_PAGE = 0,
        CLAUDE_PAGE,
        PAGE_COUNT
    };

    TouchInput touch;
    Dashboard dashboard;
    ClaudeScreen claude;

    lv_obj_t* screens[PAGE_COUNT] = {};
    Page currentPage = DASHBOARD_PAGE;   // page on screen (or sliding in)
    Page targetPage = DASHBOARD_PAGE;    // page we want to show

    ClaudeScreen::State lastClaudeState = ClaudeScreen::OFFLINE;

    MonitorStats::Claude hooksStatus;   // Claude Code, via server.py
    MonitorStats::Claude appStatus;     // Claude desktop app, via Bluetooth
    bool appConnected = false;

    void refreshClaude();
    static int rank(const String& state);

    void show(Page page);
    void applyPage();
};
