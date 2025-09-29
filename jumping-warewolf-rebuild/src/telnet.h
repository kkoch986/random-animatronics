#pragma once

#include "ESPTelnet.h"
#include "dmx.h"
#include "state_manager.h"
#include <Arduino.h>

class TelnetController {
public:
  TelnetController();
  ~TelnetController() = default;

  bool begin();
  void loop();
  void setDMXController(DMXController *controller);
  void setStateManager(StateManager *manager);

private:
  ESPTelnet telnet;
  DMXController *dmxController;
  StateManager *stateManager;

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

  void printState();
  void printHelp();
  const char* getStateName(State state);
};
