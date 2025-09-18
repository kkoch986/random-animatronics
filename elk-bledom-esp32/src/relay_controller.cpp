#include "relay_controller.h"

RelayController::RelayController()
    : relayPin1(-1), relayPin2(-1), relay1State(false), relay2State(false),
      initialized(false) {}

RelayController::RelayController(int pin1, int pin2)
    : relayPin1(pin1), relayPin2(pin2), relay1State(false), relay2State(false),
      initialized(false) {}

void RelayController::begin() {
  if (relayPin1 >= 0) {
    pinMode(relayPin1, OUTPUT);
    digitalWrite(relayPin1, OFF_STATE);
    relay1State = false;
  }

  if (relayPin2 >= 0) {
    pinMode(relayPin2, OUTPUT);
    digitalWrite(relayPin2, OFF_STATE);
    relay2State = false;
  }

  initialized = true;
}

void RelayController::setPins(int pin1, int pin2) {
  relayPin1 = pin1;
  relayPin2 = pin2;

  if (initialized) {
    begin(); // Re-initialize with new pins
  }
}

void RelayController::relayOn(int relayNumber) { setRelay(relayNumber, true); }

void RelayController::relayOff(int relayNumber) {
  setRelay(relayNumber, false);
}

void RelayController::setRelay(int relayNumber, bool state) {
  if (!initialized) {
    return;
  }

  int pin = getPin(relayNumber);
  if (pin < 0) {
    return;
  }

  digitalWrite(pin, state ? ON_STATE : OFF_STATE);

  if (relayNumber == 1) {
    relay1State = state;
  } else if (relayNumber == 2) {
    relay2State = state;
  }
}

bool RelayController::getRelayState(int relayNumber) {
  if (relayNumber == 1) {
    return relay1State;
  } else if (relayNumber == 2) {
    return relay2State;
  }
  return false;
}

int RelayController::getPin(int relayNumber) {
  if (relayNumber == 1) {
    return relayPin1;
  } else if (relayNumber == 2) {
    return relayPin2;
  }
  return -1;
}
