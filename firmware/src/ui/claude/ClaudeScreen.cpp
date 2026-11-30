#include "ClaudeScreen.h"

namespace {
    // Same palette as the dashboard
    const lv_color_t BG        = lv_color_hex(0x0A0E13);
    const lv_color_t FACE_BG   = lv_color_hex(0x111821);
    const lv_color_t WHITE     = lv_color_hex(0xF2F6FA);
    const lv_color_t SOFT      = lv_color_hex(0xC9D3DD);
    const lv_color_t MUTED     = lv_color_hex(0x8B98A5);
    const lv_color_t SLEEP     = lv_color_hex(0x3A4654);

    const lv_color_t BUSY_COLOR      = lv_color_hex(0x67E8F9);
    const lv_color_t ATTENTION_COLOR = lv_color_hex(0xFBBF24);
    const lv_color_t DONE_COLOR      = lv_color_hex(0x34D399);
    const lv_color_t BLUETOOTH_COLOR = lv_color_hex(0x60A5FA);

    constexpr int FACE_SIZE = 92;
    constexpr int EYE_WIDTH = 10;
    constexpr int EYES_WIDTH = 44;
}

// --------------------------------------------------------------- animation

void ClaudeScreen::lookAroundCb(void* obj, int32_t value) {
    lv_obj_set_style_translate_x(static_cast<lv_obj_t*>(obj), value, 0);
}

void ClaudeScreen::pulseCb(void* obj, int32_t value) {
    lv_obj_set_style_border_opa(static_cast<lv_obj_t*>(obj), value, 0);
}

// ----------------------------------------------------------------- helpers

ClaudeScreen::State ClaudeScreen::parseState(const String& state) {
    if (state == "idle")      return IDLE;
    if (state == "busy")      return BUSY;
    if (state == "attention") return ATTENTION;
    if (state == "done")      return DONE;
    return OFFLINE;
}

lv_color_t ClaudeScreen::stateColor(State state) {
    switch (state) {
        case BUSY:      return BUSY_COLOR;
        case ATTENTION: return ATTENTION_COLOR;
        case DONE:      return DONE_COLOR;
        case IDLE:      return MUTED;
        default:        return SLEEP;
    }
}

void ClaudeScreen::formatSince(int seconds, char* out, size_t size) {
    if (seconds < 60)        snprintf(out, size, "%ds", seconds);
    else if (seconds < 3600) snprintf(out, size, "%dm", seconds / 60);
    else                     snprintf(out, size, "%dh", seconds / 3600);
}

void ClaudeScreen::setEyes(int height) {
    lv_obj_set_height(leftEye, height);
    lv_obj_set_height(rightEye, height);
    int radius = (height < EYE_WIDTH ? height : EYE_WIDTH) / 2;
    lv_obj_set_style_radius(leftEye, radius, 0);
    lv_obj_set_style_radius(rightEye, radius, 0);
}

void ClaudeScreen::setMouth(int width, int height) {
    lv_obj_set_size(mouth, width, height);
    lv_obj_set_style_radius(mouth, height / 2, 0);
    lv_obj_align(mouth, LV_ALIGN_CENTER, 0, 22);
}

// ------------------------------------------------------------------- build

void ClaudeScreen::begin(lv_obj_t* screen) {
    lv_obj_set_style_bg_color(screen, BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* header = lv_label_create(screen);
    lv_label_set_text(header, "CLAUDE");
    lv_obj_set_style_text_font(header, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(header, MUTED, 0);
    lv_obj_set_style_text_letter_space(header, 2, 0);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 16);

    bluetoothIcon = lv_label_create(screen);
    lv_label_set_text(bluetoothIcon, LV_SYMBOL_BLUETOOTH);
    lv_obj_set_style_text_font(bluetoothIcon, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(bluetoothIcon, SLEEP, 0);
    lv_obj_align_to(bluetoothIcon, header, LV_ALIGN_OUT_RIGHT_MID, 6, 0);

    // Face
    face = lv_obj_create(screen);
    lv_obj_remove_style_all(face);
    lv_obj_set_size(face, FACE_SIZE, FACE_SIZE);
    lv_obj_align(face, LV_ALIGN_CENTER, 0, -22);
    lv_obj_set_style_radius(face, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(face, FACE_BG, 0);
    lv_obj_set_style_bg_opa(face, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(face, 3, 0);
    lv_obj_set_style_border_color(face, SLEEP, 0);
    lv_obj_set_style_border_opa(face, LV_OPA_COVER, 0);
    lv_obj_clear_flag(face, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    eyes = lv_obj_create(face);
    lv_obj_remove_style_all(eyes);
    lv_obj_set_size(eyes, EYES_WIDTH, 24);
    lv_obj_align(eyes, LV_ALIGN_CENTER, 0, -6);

    leftEye = lv_obj_create(eyes);
    rightEye = lv_obj_create(eyes);
    for (lv_obj_t* eye : { leftEye, rightEye }) {
        lv_obj_remove_style_all(eye);
        lv_obj_set_width(eye, EYE_WIDTH);
        lv_obj_set_style_bg_color(eye, WHITE, 0);
        lv_obj_set_style_bg_opa(eye, LV_OPA_COVER, 0);
    }
    lv_obj_align(leftEye, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_align(rightEye, LV_ALIGN_RIGHT_MID, 0, 0);

    mouth = lv_obj_create(face);
    lv_obj_remove_style_all(mouth);
    lv_obj_set_style_bg_color(mouth, MUTED, 0);
    lv_obj_set_style_bg_opa(mouth, LV_OPA_COVER, 0);

    sleepLabel = lv_label_create(screen);
    lv_label_set_text(sleepLabel, "z Z");
    lv_obj_set_style_text_font(sleepLabel, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(sleepLabel, MUTED, 0);
    lv_obj_align_to(sleepLabel, face, LV_ALIGN_OUT_TOP_RIGHT, 8, 10);

    // Text below the face
    statusLabel = lv_label_create(screen);
    lv_obj_set_style_text_font(statusLabel, &lv_font_montserrat_20, 0);
    lv_obj_align(statusLabel, LV_ALIGN_CENTER, 0, 46);

    detailLabel = lv_label_create(screen);
    // Up to two lines, then "..."
    lv_obj_set_size(detailLabel, 212,
                    2 * lv_font_get_line_height(&lv_font_montserrat_14));
    lv_label_set_long_mode(detailLabel, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(detailLabel, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(detailLabel, SOFT, 0);
    lv_obj_set_style_text_align(detailLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(detailLabel, LV_ALIGN_TOP_MID, 0, 176);

    footerLabel = lv_label_create(screen);
    lv_obj_set_size(footerLabel, 212,
                    lv_font_get_line_height(&lv_font_montserrat_12));
    lv_label_set_long_mode(footerLabel, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(footerLabel, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(footerLabel, MUTED, 0);
    lv_obj_set_style_text_align(footerLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(footerLabel, LV_ALIGN_BOTTOM_MID, 0, -14);

    built = true;
    current = IDLE;          // force applyState to run
    showOffline();
}

// ------------------------------------------------------------------ states

void ClaudeScreen::applyState(State state) {
    if (state == current) return;
    current = state;

    lv_color_t color = stateColor(state);

    lv_anim_del(eyes, lookAroundCb);
    lv_anim_del(face, pulseCb);
    lv_obj_set_style_translate_x(eyes, 0, 0);
    lv_obj_set_style_border_opa(face, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(face, color, 0);
    lv_obj_set_style_text_color(statusLabel,
        state == IDLE ? WHITE : state == OFFLINE ? MUTED : color, 0);
    lv_obj_add_flag(sleepLabel, LV_OBJ_FLAG_HIDDEN);

    lv_anim_t a;
    lv_anim_init(&a);

    switch (state) {
        case OFFLINE:
            setEyes(3);
            setMouth(0, 0);
            lv_obj_clear_flag(sleepLabel, LV_OBJ_FLAG_HIDDEN);
            break;

        case IDLE:
            setEyes(14);
            setMouth(14, 4);
            break;

        case BUSY:
            setEyes(18);
            setMouth(10, 4);
            // Eyes glance left and right while Claude works
            lv_anim_set_var(&a, eyes);
            lv_anim_set_exec_cb(&a, lookAroundCb);
            lv_anim_set_values(&a, -7, 7);
            lv_anim_set_time(&a, 900);
            lv_anim_set_playback_time(&a, 900);
            lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
            lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
            lv_anim_start(&a);
            break;

        case ATTENTION:
            setEyes(22);
            setMouth(8, 8);          // little "o"
            // Ring pulses until you answer
            lv_anim_set_var(&a, face);
            lv_anim_set_exec_cb(&a, pulseCb);
            lv_anim_set_values(&a, LV_OPA_20, LV_OPA_COVER);
            lv_anim_set_time(&a, 500);
            lv_anim_set_playback_time(&a, 500);
            lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
            lv_anim_start(&a);
            break;

        case DONE:
            setEyes(6);              // happy squint
            setMouth(24, 6);
            break;
    }
}

void ClaudeScreen::update(const MonitorStats::Claude& claude) {
    if (!built) return;

    State state = parseState(claude.state);
    applyState(state);

    switch (state) {
        case OFFLINE:
            lv_label_set_text(statusLabel, "No session");
            lv_label_set_text(detailLabel, "Start Claude to wake me");
            break;

        case IDLE:
            lv_label_set_text(statusLabel, "Idle");
            lv_label_set_text(detailLabel, "Waiting for a prompt");
            break;

        case BUSY:
            lv_label_set_text(statusLabel, "Working");
            if (claude.detail.length() > 0 && claude.tool.length() == 0) {
                lv_label_set_text(detailLabel, claude.detail.c_str());
            } else if (claude.detail.length() > 0) {
                lv_label_set_text_fmt(detailLabel, "%s: %s",
                                      claude.tool.c_str(),
                                      claude.detail.c_str());
            } else {
                lv_label_set_text(detailLabel, claude.tool.length() > 0
                                  ? claude.tool.c_str() : "Thinking");
            }
            break;

        case ATTENTION:
            lv_label_set_text(statusLabel, "Needs you");
            if (claude.tool.length() == 0) {
                lv_label_set_text(detailLabel, claude.detail.c_str());
            } else if (claude.detail.length() > 0) {
                lv_label_set_text_fmt(detailLabel, "Allow %s?\n%s",
                                      claude.tool.c_str(),
                                      claude.detail.c_str());
            } else {
                lv_label_set_text_fmt(detailLabel, "Allow %s?",
                                      claude.tool.c_str());
            }
            break;

        case DONE:
            lv_label_set_text(statusLabel, "Done");
            lv_label_set_text(detailLabel, "Your turn");
            break;
    }

    if (state == OFFLINE) {
        lv_label_set_text(footerLabel, "");
        return;
    }

    char since[12];
    formatSince(claude.since, since, sizeof(since));

    if (claude.sessions > 1) {
        lv_label_set_text_fmt(footerLabel, "%s  |  %d sessions  |  %s",
                              claude.project.c_str(), claude.sessions, since);
    } else {
        lv_label_set_text_fmt(footerLabel, "%s  |  %s",
                              claude.project.c_str(), since);
    }
}

void ClaudeScreen::setBluetooth(bool connected) {
    if (!built) return;
    lv_obj_set_style_text_color(bluetoothIcon,
                                connected ? BLUETOOTH_COLOR : SLEEP, 0);
}

void ClaudeScreen::showOffline() {
    MonitorStats::Claude none;
    update(none);
}
