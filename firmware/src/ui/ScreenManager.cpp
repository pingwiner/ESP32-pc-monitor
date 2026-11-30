#include "ScreenManager.h"

void ScreenManager::begin() {
    touch.begin();

    for (int i = 0; i < PAGE_COUNT; i++) {
        screens[i] = lv_obj_create(nullptr);
    }

    dashboard.begin(screens[DASHBOARD_PAGE]);
    claude.begin(screens[CLAUDE_PAGE]);

    currentPage = targetPage = DASHBOARD_PAGE;
    lv_scr_load(screens[currentPage]);
}

void ScreenManager::show(Page page) {
    targetPage = page;
    applyPage();
}

void ScreenManager::applyPage() {
    if (targetPage == currentPage) return;

    // LVGL 8.3 drops a new slide requested before the previous one has
    // started, so wait for it to finish; poll() retries on the next loop.
    if (lv_disp_get_default()->scr_to_load != nullptr) return;

    lv_scr_load_anim_t anim = targetPage > currentPage
        ? LV_SCR_LOAD_ANIM_MOVE_LEFT
        : LV_SCR_LOAD_ANIM_MOVE_RIGHT;

    currentPage = targetPage;
    lv_scr_load_anim(screens[currentPage], anim, 250, 0, false);
}

void ScreenManager::poll() {
    if (touch.wasPressed()) {
        show(static_cast<Page>((targetPage + 1) % PAGE_COUNT));
    }
    applyPage();
}

void ScreenManager::update(const MonitorStats& stats) {
    dashboard.update(stats);
    hooksStatus = stats.claude;
    refreshClaude();
}

void ScreenManager::updateApp(const MonitorStats::Claude& app, bool connected) {
    appStatus = app;
    appConnected = connected;
    refreshClaude();
}

void ScreenManager::showOffline() {
    dashboard.showOffline();
    // The server is gone, but the desktop app may still be talking
    // to us over Bluetooth
    hooksStatus = MonitorStats::Claude();
    refreshClaude();
}

int ScreenManager::rank(const String& state) {
    if (state == "attention") return 4;
    if (state == "busy")      return 3;
    if (state == "done")      return 2;
    if (state == "idle")      return 1;
    return 0;
}

void ScreenManager::refreshClaude() {
    // Show whichever source matters most right now; on a tie prefer
    // Claude Code, which knows the project name
    MonitorStats::Claude merged =
        rank(appStatus.state) > rank(hooksStatus.state) ? appStatus : hooksStatus;

    merged.sessions = hooksStatus.sessions + appStatus.sessions;
    merged.working = hooksStatus.working + appStatus.working;

    claude.setBluetooth(appConnected);
    claude.update(merged);

    // Like the buddy: jump to the Claude screen when it needs you
    ClaudeScreen::State state = ClaudeScreen::parseState(merged.state);
    if (state == ClaudeScreen::ATTENTION &&
        lastClaudeState != ClaudeScreen::ATTENTION) {
        show(CLAUDE_PAGE);
    }
    lastClaudeState = state;
}
