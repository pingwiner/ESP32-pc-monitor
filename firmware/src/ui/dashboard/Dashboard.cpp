#include "Dashboard.h"

namespace {
    // Palette from the canvas design
    const lv_color_t BG          = lv_color_hex(0x0A0E13);
    const lv_color_t TRACK       = lv_color_hex(0x1A232E);
    const lv_color_t WHITE       = lv_color_hex(0xF2F6FA);
    const lv_color_t MUTED       = lv_color_hex(0x8B98A5);

    const lv_color_t CPU_COLOR    = lv_color_hex(0x67E8F9);
    const lv_color_t MEMORY_COLOR = lv_color_hex(0x8B5CF6);
    const lv_color_t OK_COLOR     = lv_color_hex(0x34D399);
    const lv_color_t WARN_COLOR   = lv_color_hex(0xFBBF24);
    const lv_color_t CRIT_COLOR   = lv_color_hex(0xF87171);

    // Ring geometry: stroke centred on radius 112 / 100 / 88, 8 px wide
    constexpr int RING_WIDTH = 8;
    constexpr int CPU_DIAMETER     = 232;
    constexpr int MEMORY_DIAMETER  = 208;
    constexpr int THERMAL_DIAMETER = 184;

    // Load thresholds (percent)
    constexpr int WARN_LOAD = 75;
    constexpr int CRIT_LOAD = 90;
}

// ---------------------------------------------------------------- helpers

lv_obj_t* Dashboard::createArc(lv_obj_t* parent, int diameter) {
    lv_obj_t* arc = lv_arc_create(parent);
    lv_obj_remove_style_all(arc);   // drop theme padding / knob styles

    lv_obj_set_size(arc, diameter, diameter);
    lv_obj_center(arc);

    // Full ring starting at 12 o'clock, filling clockwise
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_value(arc, 0);

    lv_obj_set_style_arc_color(arc, TRACK, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, RING_WIDTH, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, false, LV_PART_MAIN);

    lv_obj_set_style_arc_width(arc, RING_WIDTH, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);

    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    return arc;
}

lv_obj_t* Dashboard::createLabel(lv_obj_t* parent, const char* text,
                                 const lv_font_t* font, lv_color_t color) {
    lv_obj_t* label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

// Transparent flex container sized to its content
lv_obj_t* Dashboard::createBox(lv_obj_t* parent, lv_flex_flow_t flow, int gap) {
    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, flow);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(box, gap, 0);
    lv_obj_set_style_pad_column(box, gap, 0);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return box;
}

Dashboard::LegendRow Dashboard::createLegendRow(lv_obj_t* parent,
                                                const char* name) {
    LegendRow row;
    lv_obj_t* box = createBox(parent, LV_FLEX_FLOW_ROW, 6);

    row.dot = lv_obj_create(box);
    lv_obj_remove_style_all(row.dot);
    lv_obj_set_size(row.dot, 6, 6);
    lv_obj_set_style_radius(row.dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(row.dot, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(row.dot, TRACK, 0);

    lv_obj_t* nameLabel = createLabel(box, name, &lv_font_montserrat_14, MUTED);
    lv_obj_set_width(nameLabel, 44);

    row.value = createLabel(box, "--", &lv_font_montserrat_14, WHITE);
    lv_obj_set_width(row.value, 48);
    lv_obj_set_style_text_align(row.value, LV_TEXT_ALIGN_RIGHT, 0);

    return row;
}

void Dashboard::setRing(lv_obj_t* arc, LegendRow& row,
                        int value, lv_color_t color) {
    lv_arc_set_value(arc, constrain(value, 0, 100));
    lv_obj_set_style_arc_color(arc, color, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(row.dot, color, 0);
}

// ------------------------------------------------------------- thresholds

lv_color_t Dashboard::loadColor(int percent, lv_color_t base) {
    if (percent >= CRIT_LOAD) return CRIT_COLOR;
    if (percent >= WARN_LOAD) return WARN_COLOR;
    return base;
}

// macOS reports thermal pressure, not a temperature.
// Map it to a 1..4 level; 0 = unknown.
int Dashboard::thermalLevel(const String& pressure) {
    if (pressure.equalsIgnoreCase("nominal"))  return 1;
    if (pressure.equalsIgnoreCase("fair"))     return 2;
    if (pressure.equalsIgnoreCase("serious"))  return 3;
    if (pressure.equalsIgnoreCase("critical")) return 4;
    return 0;
}

lv_color_t Dashboard::thermalColor(int level) {
    if (level >= 3) return CRIT_COLOR;
    if (level == 2) return WARN_COLOR;
    if (level == 1) return OK_COLOR;
    return TRACK;
}

const char* Dashboard::thermalText(int level) {
    switch (level) {
        case 1:  return "OK";
        case 2:  return "FAIR";
        case 3:  return "HOT";
        case 4:  return "CRIT";
        default: return "--";
    }
}

// ------------------------------------------------------------------ build

void Dashboard::begin(lv_obj_t* screen) {

    lv_obj_set_style_bg_color(screen, BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    cpuArc     = createArc(screen, CPU_DIAMETER);
    memoryArc  = createArc(screen, MEMORY_DIAMETER);
    thermalArc = createArc(screen, THERMAL_DIAMETER);

    // Centre stack: date / time / legend
    lv_obj_t* centre = createBox(screen, LV_FLEX_FLOW_COLUMN, 4);
    lv_obj_center(centre);

    dateLabel = createLabel(centre, "--- -- ---", &lv_font_montserrat_12, MUTED);
    lv_obj_set_style_text_letter_space(dateLabel, 1, 0);

    clockLabel = createLabel(centre, "--:--", &lv_font_montserrat_36, WHITE);

    lv_obj_t* legend = createBox(centre, LV_FLEX_FLOW_COLUMN, 3);
    lv_obj_set_style_pad_top(legend, 6, 0);

    cpuRow     = createLegendRow(legend, "CPU");
    memoryRow  = createLegendRow(legend, "MEM");
    thermalRow = createLegendRow(legend, "TEMP");
}

// ----------------------------------------------------------------- update

void Dashboard::update(const MonitorStats& stats) {
    if (stats.date.length() > 0) {
        // Built-in Montserrat has no "·" glyph: swap it for a space
        String date = stats.date;
        date.replace(" \xC2\xB7 ", " ");
        date.replace("\xC2\xB7", " ");
        lv_label_set_text(dateLabel, date.c_str());
    }

    if (stats.time.length() > 0) {
        lv_label_set_text(clockLabel, stats.time.c_str());
    }

    int cpu = lroundf(stats.cpuUsage);
    setRing(cpuArc, cpuRow, cpu, loadColor(cpu, CPU_COLOR));
    lv_label_set_text_fmt(cpuRow.value, "%d%%", cpu);

    int mem = lroundf(stats.memoryPercent);
    setRing(memoryArc, memoryRow, mem, loadColor(mem, MEMORY_COLOR));
    lv_label_set_text_fmt(memoryRow.value, "%d%%", mem);

    int level = thermalLevel(stats.thermalPressure);
    setRing(thermalArc, thermalRow, level * 25, thermalColor(level));
    lv_label_set_text(thermalRow.value, thermalText(level));
}

void Dashboard::showOffline() {
    setRing(cpuArc, cpuRow, 0, TRACK);
    setRing(memoryArc, memoryRow, 0, TRACK);
    setRing(thermalArc, thermalRow, 0, TRACK);

    lv_label_set_text(cpuRow.value, "--");
    lv_label_set_text(memoryRow.value, "--");
    lv_label_set_text(thermalRow.value, "--");
}
