#include "BuddyProtocol.h"

#include <string.h>

void BuddyProtocol::setSender(SendFn fn, void* context) {
    send = fn;
    sendContext = context;
}

void BuddyProtocol::setDeviceName(const char* name) {
    strncpy(deviceName, name, sizeof(deviceName) - 1);
    deviceName[sizeof(deviceName) - 1] = '\0';
}

// ------------------------------------------------------------------ input

void BuddyProtocol::feed(const uint8_t* data, size_t length, uint32_t nowMs) {
    for (size_t i = 0; i < length; i++) {
        char c = static_cast<char>(data[i]);

        if (c == '\n') {
            if (!lineOverflow && lineLength > 0) {
                handleLine(line, lineLength, nowMs);
            }
            lineLength = 0;
            lineOverflow = false;
            continue;
        }

        if (lineLength < MAX_LINE) {
            line[lineLength++] = c;
        } else {
            lineOverflow = true;     // drop this line, resync at next '\n'
        }
    }
}

void BuddyProtocol::handleLine(const char* text, size_t length, uint32_t nowMs) {
    JsonDocument doc;
    if (deserializeJson(doc, text, length)) {
        return;                      // not JSON: ignore
    }

    // Commands: every one with a "cmd" field needs an ack
    const char* cmd = doc["cmd"] | "";

    if (strcmp(cmd, "status") == 0) {
        sendStatus(nowMs);
    } else if (strcmp(cmd, "name") == 0) {
        const char* name = doc["name"] | "";
        if (name[0] != '\0') setDeviceName(name);
        sendAck("name", true);
    } else if (strcmp(cmd, "owner") == 0) {
        strncpy(ownerName, doc["name"] | "", sizeof(ownerName) - 1);
        sendAck("owner", true);
    } else if (strcmp(cmd, "unpair") == 0) {
        unpairRequested = true;
        sendAck("unpair", true);
    } else if (cmd[0] != '\0') {
        // Character-pack folder push isn't supported: per the spec we
        // don't ack char_begin, so the desktop times out and reports it.
    }

    if (cmd[0] != '\0') return;

    // Turn events and time sync aren't used on this device
    if (!doc["evt"].isNull() || !doc["time"].isNull()) return;

    // Heartbeat snapshot
    if (doc["total"].isNull()) return;

    snapshot.total   = doc["total"] | 0;
    snapshot.running = doc["running"] | 0;
    snapshot.waiting = doc["waiting"] | 0;
    snapshot.msg     = doc["msg"] | "";

    JsonObject prompt = doc["prompt"];
    snapshot.hasPrompt  = !prompt.isNull();
    snapshot.promptTool = prompt["tool"] | "";
    snapshot.promptHint = prompt["hint"] | "";

    lastSnapshotMs = nowMs ? nowMs : 1;
    recompute(nowMs);
}

// ----------------------------------------------------------------- output

void BuddyProtocol::sendJson(const JsonDocument& doc) {
    if (!send) return;

    char buffer[256];
    size_t length = serializeJson(doc, buffer, sizeof(buffer) - 1);
    buffer[length++] = '\n';
    send(buffer, length, sendContext);
}

void BuddyProtocol::sendAck(const char* cmd, bool ok) {
    JsonDocument doc;
    doc["ack"] = cmd;
    doc["ok"] = ok;
    doc["n"] = 0;
    sendJson(doc);
}

void BuddyProtocol::sendStatus(uint32_t nowMs) {
    JsonDocument doc;
    doc["ack"] = "status";
    doc["ok"] = true;
    doc["n"] = 0;

    JsonObject data = doc["data"].to<JsonObject>();
    data["name"] = deviceName;

    JsonObject sys = data["sys"].to<JsonObject>();
    sys["up"] = nowMs / 1000;
    sys["heap"] = freeHeap;

    sendJson(doc);
}

// ------------------------------------------------------------------ state

void BuddyProtocol::onDisconnected() {
    lastSnapshotMs = 0;
    lineLength = 0;
    lineOverflow = false;
    snapshot = Snapshot();
    recompute(millis());
}

void BuddyProtocol::tick(uint32_t nowMs) {
    if (lastSnapshotMs != 0 && nowMs - lastSnapshotMs > LINK_TIMEOUT_MS) {
        lastSnapshotMs = 0;          // treat the link as dead
    }
    recompute(nowMs);
}

void BuddyProtocol::recompute(uint32_t nowMs) {
    MonitorStats::Claude next;
    next.project = "Claude app";

    if (lastSnapshotMs == 0) {
        next.state = "offline";
        next.project = "";
    } else if (snapshot.waiting > 0) {
        next.state = "attention";
        next.tool = snapshot.promptTool;
        next.detail = snapshot.hasPrompt ? snapshot.promptHint : snapshot.msg;
    } else if (snapshot.running > 0) {
        next.state = "busy";
        next.detail = snapshot.msg;
    } else if (current.state == "busy" || current.state == "attention") {
        next.state = "done";         // just finished
        doneUntilMs = nowMs + DONE_MS;
    } else if (current.state == "done" && (int32_t)(doneUntilMs - nowMs) > 0) {
        next.state = "done";
    } else {
        next.state = "idle";
    }

    if (lastSnapshotMs != 0) {
        next.sessions = snapshot.total;
        next.working = snapshot.running;
    }

    if (next.state != current.state) {
        stateSinceMs = nowMs;
    }
    next.since = (nowMs - stateSinceMs) / 1000;

    bool different =
        next.state != current.state || next.tool != current.tool ||
        next.detail != current.detail ||
        next.sessions != current.sessions || next.since != current.since;

    current = next;
    if (different) changed = true;
}

bool BuddyProtocol::takeChanged() {
    bool was = changed;
    changed = false;
    return was;
}

bool BuddyProtocol::takeUnpairRequest() {
    bool was = unpairRequested;
    unpairRequested = false;
    return was;
}
