// A small Bluetooth keyboard that only sends the space bar.
// It uses the BLE library that comes with the esp32 board package (3.x).
#pragma once

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEHIDDevice.h>
#include <BLESecurity.h>

class BleSpaceKey : public BLEServerCallbacks {
public:
  BleSpaceKey(const char *name, const char *maker, uint8_t battery)
    : name(name), maker(maker), battery(battery) {}

  void begin() {
    // Standard keyboard report: modifier keys, one spare byte, six keys
    static const uint8_t reportMap[] = {
      0x05, 0x01,  // Usage Page (Generic Desktop)
      0x09, 0x06,  // Usage (Keyboard)
      0xA1, 0x01,  // Collection (Application)
      0x85, 0x01,  //   Report ID (1)
      0x05, 0x07,  //   Usage Page (Keyboard)
      0x19, 0xE0,  //   Usage Minimum (Left Control)
      0x29, 0xE7,  //   Usage Maximum (Right GUI)
      0x15, 0x00,  //   Logical Minimum (0)
      0x25, 0x01,  //   Logical Maximum (1)
      0x75, 0x01,  //   Report Size (1)
      0x95, 0x08,  //   Report Count (8)
      0x81, 0x02,  //   Input (Data, Variable, Absolute): modifier keys
      0x75, 0x08,  //   Report Size (8)
      0x95, 0x01,  //   Report Count (1)
      0x81, 0x01,  //   Input (Constant): spare byte
      0x19, 0x00,  //   Usage Minimum (0)
      0x29, 0x65,  //   Usage Maximum (101)
      0x15, 0x00,  //   Logical Minimum (0)
      0x25, 0x65,  //   Logical Maximum (101)
      0x75, 0x08,  //   Report Size (8)
      0x95, 0x06,  //   Report Count (6)
      0x81, 0x00,  //   Input (Data, Array): keys
      0xC0         // End Collection
    };

    BLEDevice::init(name);

    // Pair without a PIN and remember the computer
    BLESecurity *security = new BLESecurity();
    security->setCapability(ESP_IO_CAP_NONE);
    security->setAuthenticationMode(true, false, true);

    BLEServer *server = BLEDevice::createServer();
    server->setCallbacks(this);

    BLEHIDDevice *hid = new BLEHIDDevice(server);
    hid->manufacturer()->setValue(maker);
    hid->pnp(0x02, 0xE502, 0xA111, 0x0210);
    hid->hidInfo(0x00, 0x01);
    hid->reportMap((uint8_t *)reportMap, sizeof(reportMap));
    keys = hid->inputReport(1);
    hid->setBatteryLevel(battery);
    hid->startServices();

    BLEAdvertising *advertising = BLEDevice::getAdvertising();
    advertising->setAppearance(HID_KEYBOARD);
    advertising->addServiceUUID(hid->hidService()->getUUID());
    advertising->setScanResponse(true);
    BLEDevice::startAdvertising();
  }

  bool isConnected() const {
    return connected;
  }

  // Press and release the space bar
  void sendSpace() {
    if (!connected) return;
    send(0x2C);  // 0x2C is the space bar
    delay(10);
    send(0x00);
  }

  void onConnect(BLEServer *) override {
    connected = true;
  }

  void onDisconnect(BLEServer *) override {
    connected = false;
    BLEDevice::startAdvertising();  // Let the computer connect again
  }

private:
  void send(uint8_t key) {
    uint8_t report[8] = { 0, 0, key, 0, 0, 0, 0, 0 };
    keys->setValue(report, sizeof(report));
    keys->notify();
  }

  String name;
  String maker;
  uint8_t battery;
  volatile bool connected = false;
  BLECharacteristic *keys = nullptr;
};
