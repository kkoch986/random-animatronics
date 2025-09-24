#pragma once

enum State {
  HOMING_LATCH,
  HOMING_DRIVE,
  HOME,
  DEPLOY_START, // latch switch is still set and hasnt been unset yet
  DEPLOYING,    // latch switch has been unset, deploying
  DEPLOYED,     // fully deployed
};

class StateManager {
private:
  State currentState;
  State desiredState;

  bool latchSwitch;
  bool homeSwitch;
  bool triggerSwitch;

public:
  void setup();
  void loop();

  State getCurrentState() { return currentState; }

  void deploy();
  void home();
};
