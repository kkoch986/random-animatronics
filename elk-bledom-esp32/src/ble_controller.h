#pragma once
#include "config.h"
#include <NimBLEDevice.h>

enum class BLEConnectionState { DISCONNECTED, SCANNING, CONNECTING, CONNECTED };

enum class LightPattern {
  STATIC_RED = 0,
  STATIC_BLUE = 1,
  STATIC_GREEN = 2,
  STATIC_CYAN = 3,
  STATIC_YELLOW = 4,
  STATIC_PURPLE = 5,
  STATIC_WHITE = 6,
  THREE_COLOR_JUMP = 7,
  SEVEN_COLOR_JUMP = 8,
  THREE_COLOR_FADE = 9,
  SEVEN_COLOR_FADE = 10,
  RED_GRADUAL = 11,
  GREEN_GRADUAL = 12,
  BLUE_GRADUAL = 13,
  YELLOW_GRADUAL = 14,
  CYAN_GRADUAL = 15,
  PURPLE_GRADUAL = 16,
  WHITE_GRADUAL = 17,
  RED_GREEN_FADE = 18,
  RED_BLUE_FADE = 19,
  GREEN_BLUE_FADE = 20,
  SEVEN_COLOR_STROBE = 21,
  RED_STROBE = 22,
  GREEN_STROBE = 23,
  BLUE_STROBE = 24,
  YELLOW_STROBE = 25,
  CYAN_STROBE = 26,
  PURPLE_STROBE = 27,
  WHITE_STROBE = 28,
};

class BLEController {
public:
  BLEController();
  ~BLEController();

  bool initialize();
  void update();

  BLEConnectionState getConnectionState() const { return connectionState; }
  bool isConnected() const {
    return connectionState == BLEConnectionState::CONNECTED;
  }

  bool sendPowerCommand(bool powerOn);
  bool sendColorCommand(uint8_t red, uint8_t green, uint8_t blue);
  bool sendBrightnessCommand(uint8_t brightness);
  bool sendPatternCommand(LightPattern mode);
  bool sendSpeedCommand(uint8_t speed);

private:
  class ClientCallbacks : public NimBLEClientCallbacks {
  public:
    ClientCallbacks(BLEController *controller) : controller(controller) {}
    void onConnect(NimBLEClient *pClient) override;
    void onDisconnect(NimBLEClient *pClient, int reason) override;

  private:
    BLEController *controller;
  };

  class ScanCallbacks : public NimBLEScanCallbacks {
  public:
    ScanCallbacks(BLEController *controller) : controller(controller) {}
    void onResult(const NimBLEAdvertisedDevice *advertisedDevice) override;
    void onScanEnd(const NimBLEScanResults &results, int reason) override;

  private:
    BLEController *controller;
  };

  bool connectToDevice();
  bool sendCommand(const uint8_t *cmd, size_t length);
  void startScanning();

  BLEConnectionState connectionState;
  const NimBLEAdvertisedDevice *targetDevice;
  NimBLEClient *bleClient;
  NimBLERemoteCharacteristic *characteristic;

  ClientCallbacks clientCallbacks;
  ScanCallbacks scanCallbacks;
  bool _deviceFound;

  unsigned long _lastKeepalive;
  static const unsigned long KEEPALIVE_INTERVAL = 1000;

  static const uint32_t DEFAULT_SCAN_TIME_MS = 5000;
  static const uint32_t SCAN_TIME_MS = 5000;
  static const uint32_t CONNECT_TIMEOUT_MS = 5000;
};
