#pragma once

#include <Arduino.h>
#include "BuddyProtocol.h"

// Bluetooth LE link to the Claude desktop app (Developer -> Hardware Buddy).
// Advertises a Nordic UART Service as "Claude-XXXX" using NimBLE.
class BuddyLink {
public:
    void begin();

    // Call every loop iteration
    void loop();

    bool connected() const;
    const char* name() const { return deviceName; }

    BuddyProtocol& protocol() { return proto; }

private:
    BuddyProtocol proto;
    char deviceName[16] = "Claude";

    static void sendLine(const char* data, size_t length, void* context);
};
