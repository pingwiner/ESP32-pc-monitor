#include "BuddyLink.h"

#include <NimBLEDevice.h>
#include <freertos/FreeRTOS.h>
#include <freertos/stream_buffer.h>

namespace {
    const char* SERVICE_UUID = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
    const char* RX_UUID      = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"; // desktop writes
    const char* TX_UUID      = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"; // device notifies

    NimBLEServer* server = nullptr;
    NimBLECharacteristic* txChar = nullptr;

    // NimBLE callbacks run on the BLE host task; bytes are handed to
    // loop() through this buffer so parsing and LVGL stay on one task.
    StreamBufferHandle_t rxBuffer = nullptr;

    volatile bool isConnected = false;
    volatile bool disconnectedEvent = false;
    volatile uint16_t peerMtu = 23;

    class ServerCallbacks : public NimBLEServerCallbacks {
        void onConnect(NimBLEServer*, ble_gap_conn_desc*) override {
            isConnected = true;
            Serial.println("Buddy: desktop connected");
        }

        void onDisconnect(NimBLEServer*, ble_gap_conn_desc*) override {
            isConnected = false;
            disconnectedEvent = true;
            peerMtu = 23;
            Serial.println("Buddy: desktop disconnected");
            // NimBLE restarts advertising by itself
        }

        void onMTUChange(uint16_t mtu, ble_gap_conn_desc*) override {
            peerMtu = mtu;
        }
    };

    class RxCallbacks : public NimBLECharacteristicCallbacks {
        void onWrite(NimBLECharacteristic* characteristic) override {
            NimBLEAttValue value = characteristic->getValue();
            if (rxBuffer && value.length() > 0) {
                xStreamBufferSend(rxBuffer, value.data(), value.length(), 0);
            }
        }
    };

    ServerCallbacks serverCallbacks;
    RxCallbacks rxCallbacks;
}

void BuddyLink::begin() {
    // Last two MAC bytes tell several devices apart in the picker
    uint64_t mac = ESP.getEfuseMac();
    snprintf(deviceName, sizeof(deviceName), "Claude-%02X%02X",
             (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));

    rxBuffer = xStreamBufferCreate(8192, 1);

    proto.setDeviceName(deviceName);
    proto.setSender(sendLine, this);

    NimBLEDevice::init(deviceName);
    NimBLEDevice::setMTU(247);

    server = NimBLEDevice::createServer();
    server->setCallbacks(&serverCallbacks, false);

    NimBLEService* service = server->createService(SERVICE_UUID);

    NimBLECharacteristic* rx = service->createCharacteristic(
        RX_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
    rx->setCallbacks(&rxCallbacks);

    txChar = service->createCharacteristic(TX_UUID, NIMBLE_PROPERTY::NOTIFY);

    service->start();

    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID(SERVICE_UUID);
    advertising->setScanResponse(true);
    advertising->start();

    Serial.printf("Buddy: advertising as %s\n", deviceName);
}

void BuddyLink::loop() {
    uint32_t now = millis();

    if (disconnectedEvent) {
        disconnectedEvent = false;
        proto.onDisconnected();
    }

    uint8_t chunk[256];
    size_t received;
    while (rxBuffer &&
           (received = xStreamBufferReceive(rxBuffer, chunk, sizeof(chunk), 0)) > 0) {
        proto.freeHeap = ESP.getFreeHeap();
        proto.feed(chunk, received, now);
    }

    proto.tick(now);

    if (proto.takeUnpairRequest()) {
        Serial.println("Buddy: unpair requested, erasing bonds");
        NimBLEDevice::deleteAllBonds();
    }
}

bool BuddyLink::connected() const {
    return isConnected;
}

void BuddyLink::sendLine(const char* data, size_t length, void*) {
    if (!txChar || !isConnected) return;

    // Notifications are limited to MTU - 3 bytes; the desktop joins
    // fragments back together until '\n'.
    size_t maxChunk = peerMtu > 3 ? peerMtu - 3 : 20;

    for (size_t offset = 0; offset < length; offset += maxChunk) {
        size_t n = length - offset < maxChunk ? length - offset : maxChunk;
        txChar->notify(reinterpret_cast<const uint8_t*>(data + offset), n);
    }
}
