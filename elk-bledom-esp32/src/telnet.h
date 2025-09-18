#pragma once

#include "ESPTelnet.h"
#include "ble_controller.h"
#include "dmx.h"
#include <Arduino.h>

class TelnetController {
public:
  TelnetController();
  ~TelnetController() = default;

  bool begin();
  void loop();
  void setBLEController(BLEController *controller);
  void setDMXController(DMXController *controller);
  void setTestRunning(bool *testRunning);
  void setFadeStep(int *fadeStep);
  void setLastFadeUpdate(unsigned long *lastFadeUpdate);

private:
  ESPTelnet telnet;
  BLEController *bleController;
  DMXController *dmxController;

  static void onConnect(String ip);
  static void onDisconnect(String ip);
  static void onReconnect(String ip);
  static void onConnectionAttempt(String ip);
  static void onInput(String str);

  static TelnetController *instance;

  void handleConnect(String ip);
  void handleDisconnect(String ip);
  void handleReconnect(String ip);
  void handleConnectionAttempt(String ip);
  void handleInput(String str);

  void printPatterns();
  void printHelp();
};
