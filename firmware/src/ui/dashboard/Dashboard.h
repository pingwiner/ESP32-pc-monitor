#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include "../../network/MonitorClient.h"

// Round "three rings" system monitor layout (240x240).
//   outer ring  - CPU load
//   middle ring - memory usage
//   inner ring  - thermal pressure
//   centre      - date, time and a small legend with values
class Dashboard {
public:
    // Builds the dashboard on the given LVGL screen object
    void begin(lv_obj_t* screen);
    void update(const MonitorStats& stats);

    // Call when the server can't be reached: values become "--".
    void showOffline();

private:
    struct LegendRow {
        lv_obj_t* dot = nullptr;
        lv_obj_t* value = nullptr;
    };

    lv_obj_t* cpuArc = nullptr;
    lv_obj_t* memoryArc = nullptr;
    lv_obj_t* thermalArc = nullptr;

    lv_obj_t* dateLabel = nullptr;
    lv_obj_t* clockLabel = nullptr;

    LegendRow cpuRow;
    LegendRow memoryRow;
    LegendRow thermalRow;

    lv_obj_t* createArc(lv_obj_t* parent, int diameter);
    lv_obj_t* createLabel(lv_obj_t* parent, const char* text,
                          const lv_font_t* font, lv_color_t color);
    lv_obj_t* createBox(lv_obj_t* parent, lv_flex_flow_t flow, int gap);
    LegendRow createLegendRow(lv_obj_t* parent, const char* name);

    void setRing(lv_obj_t* arc, LegendRow& row,
                 int value, lv_color_t color);

    static lv_color_t loadColor(int percent, lv_color_t base);
    static int thermalLevel(const String& pressure);
    static lv_color_t thermalColor(int level);
    static const char* thermalText(int level);
};
