#pragma once

#include <Arduino.h>

class RelayController {
public:
  RelayController();
  RelayController(int pin1, int pin2);
  ~RelayController() = default;

  void begin();
  void setPins(int pin1, int pin2);
  void relayOn(int relayNumber);
  void relayOff(int relayNumber);
  void setRelay(int relayNumber, bool state);
  bool getRelayState(int relayNumber);

private:
  int relayPin1;
  int relayPin2;
  bool relay1State;
  bool relay2State;
  bool initialized;

  int getPin(int relayNumber);

  static const int ON_STATE = HIGH;
  static const int OFF_STATE = LOW;
};
