#include <Arduino.h>
#include <WiFi.h>

#include "display/ST7789.h"
#include "network/MonitorClient.h"
#include "ui/ScreenManager.h"
#include "display/LVGLDisplay.h"
#include "network/buddy/BuddyLink.h"
#include "network/WifiConfig.h"

ST7789 display;
MonitorClient monitor;
MonitorStats stats;
ScreenManager screens;
LVGLDisplay lvglDisplay;
BuddyLink buddy;            // Claude desktop app over Bluetooth

void setup() {
	Serial.begin(115200);
	delay(1000);

	Serial.println();
	Serial.println("=== NM PC MONITOR ===");
	Serial.println("Starting display...");

	display.begin();
	lvglDisplay.begin(display);

	Serial.println("Display initialized");
	Serial.println("Starting screen manager...");

	screens.begin();          // dashboard + Claude screens, touch to switch
	lvglDisplay.update();     // draw the first screen right away

	Serial.println("Screen manager initialized");
	Serial.println("Starting Bluetooth...");
	buddy.begin();

	Serial.println("Connecting to Wi-Fi...");

	WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

	int attempts = 0;
}

constexpr uint32_t FETCH_INTERVAL_MS = 1000;
constexpr uint8_t  OFFLINE_AFTER_FAILS = 5;

void loop() {
    static uint32_t lastFetch = 0;
    static uint8_t failedFetches = 0;

    // LVGL needs to run often, not only when new stats arrive
    lvglDisplay.update();
    screens.poll();

    // Claude desktop app status arrives over Bluetooth at any time
    static bool buddyConnected = false;
    buddy.loop();
    if (buddy.protocol().takeChanged() || buddy.connected() != buddyConnected) {
        buddyConnected = buddy.connected();
        screens.updateApp(buddy.protocol().claude(), buddyConnected);
    }

    if (millis() - lastFetch >= FETCH_INTERVAL_MS) {
        lastFetch = millis();

        bool ok = false;

        if (WiFi.status() == WL_CONNECTED) {
            ok = monitor.fetch(stats);
            if (!ok) Serial.println("ERROR: monitor.fetch() failed");
        } else {
            Serial.println("Wi-Fi disconnected");
        }

        if (ok) {
            failedFetches = 0;
            screens.update(stats);
        } else if (++failedFetches == OFFLINE_AFTER_FAILS) {
            screens.showOffline();
        }
    }

    delay(5);
}
