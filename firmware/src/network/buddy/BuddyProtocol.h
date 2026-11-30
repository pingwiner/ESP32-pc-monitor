#pragma once

#include <Arduino.h>
#include "../MonitorClient.h"

// Claude desktop app "Hardware Buddy" protocol, transport-independent.
// Messages are UTF-8 JSON objects, one per line, terminated by '\n'.
// Spec: https://github.com/anthropics/claude-desktop-buddy (REFERENCE.md)
//
// BuddyLink feeds received bytes in and sends the lines this class writes.
class BuddyProtocol {
public:
    using SendFn = void (*)(const char* data, size_t length, void* context);

    // What the last heartbeat snapshot said
    struct Snapshot {
        int total = 0;          // open sessions
        int running = 0;        // sessions generating
        int waiting = 0;        // sessions blocked on a permission prompt
        String msg;             // one-line summary, e.g. "running: Bash"
        bool hasPrompt = false;
        String promptTool;      // e.g. "Bash"
        String promptHint;      // e.g. "git push"
    };

    void setSender(SendFn fn, void* context);
    void setDeviceName(const char* name);

    // Bytes from the desktop (any fragmentation)
    void feed(const uint8_t* data, size_t length, uint32_t nowMs);

    // Call regularly: handles the 30 s dead-link timeout and "done" fade
    void tick(uint32_t nowMs);

    void onDisconnected();

    // Desktop status mapped onto the same shape the hooks use
    const MonitorStats::Claude& claude() const { return current; }
    bool linked() const { return lastSnapshotMs != 0; }

    // True once after the visible status changed
    bool takeChanged();

    // True once after the desktop asked to forget this device
    bool takeUnpairRequest();

    // Filled in by the transport for status replies
    uint32_t freeHeap = 0;

private:
    static constexpr size_t MAX_LINE = 4608;            // turn events up to 4 KB
    static constexpr uint32_t LINK_TIMEOUT_MS = 30000;  // no snapshot -> dead
    static constexpr uint32_t DONE_MS = 120000;         // "done" -> "idle"

    SendFn send = nullptr;
    void* sendContext = nullptr;

    char line[MAX_LINE];
    size_t lineLength = 0;
    bool lineOverflow = false;

    char deviceName[24] = "Claude";
    char ownerName[32] = "";

    Snapshot snapshot;
    uint32_t lastSnapshotMs = 0;

    MonitorStats::Claude current;
    uint32_t stateSinceMs = 0;
    uint32_t doneUntilMs = 0;
    bool changed = true;
    bool unpairRequested = false;

    void handleLine(const char* text, size_t length, uint32_t nowMs);
    void sendAck(const char* cmd, bool ok);
    void sendStatus(uint32_t nowMs);
    void sendJson(const JsonDocument& doc);
    void recompute(uint32_t nowMs);
};
