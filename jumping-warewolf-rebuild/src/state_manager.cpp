#include "state_manager.h"
#include "config.h"
#include <Arduino.h>

void StateManager::setup() {
  currentState = HOMING_LATCH;
  desiredState = DEPLOYED;

  latchSwitch = digitalRead(LATCH_SWITCH_PIN) == LOW;
  homeSwitch = digitalRead(HOME_SWITCH_PIN) == LOW;
  triggerSwitch = digitalRead(TRIGGER_SWITCH_PIN) == LOW;

  lastLatchSwitchState = latchSwitch;
  lastHomeSwitchState = homeSwitch;
  lastTriggerSwitchState = triggerSwitch;
  lastLatchSwitchTime = millis();
  lastHomeSwitchTime = millis();
  lastTriggerSwitchTime = millis();
}

void StateManager::home() {}

void StateManager::deploy() {}

void stopAllMotors() {
  digitalWrite(MOTOR_CONTROLLER_PIN_1, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_2, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_3, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_4, LOW);
}

void turnLatchMotor() {
  digitalWrite(MOTOR_CONTROLLER_PIN_1, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_2, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_3, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_4, HIGH);
}

void turnDriveMotor() {
  digitalWrite(MOTOR_CONTROLLER_PIN_1, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_2, HIGH);
  digitalWrite(MOTOR_CONTROLLER_PIN_3, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_4, LOW);
}

void StateManager::loop() {

  // Debounced switch reading
  unsigned long currentTime = millis();

  bool triggerSwitchReading = digitalRead(TRIGGER_SWITCH_PIN) == LOW;
  if (triggerSwitchReading != lastTriggerSwitchState) {
    lastTriggerSwitchTime = currentTime;
  }
  if ((currentTime - lastTriggerSwitchTime) > DEBOUNCE_DELAY) {
    triggerSwitch = triggerSwitchReading;
  }
  lastTriggerSwitchState = triggerSwitchReading;

  bool latchSwitchReading = digitalRead(LATCH_SWITCH_PIN) == LOW;
  if (latchSwitchReading != lastLatchSwitchState) {
    lastLatchSwitchTime = currentTime;
  }
  if ((currentTime - lastLatchSwitchTime) > DEBOUNCE_DELAY) {
    latchSwitch = latchSwitchReading;
  }
  lastLatchSwitchState = latchSwitchReading;

  bool homeSwitchReading = digitalRead(HOME_SWITCH_PIN) == LOW;
  if (homeSwitchReading != lastHomeSwitchState) {
    lastHomeSwitchTime = currentTime;
  }
  if ((currentTime - lastHomeSwitchTime) > DEBOUNCE_DELAY) {
    homeSwitch = homeSwitchReading;
  }
  lastHomeSwitchState = homeSwitchReading;

  if (triggerSwitch) {
    digitalWrite(LED_BUILTIN, HIGH);
    switch (currentState) {
    case HOMING_LATCH:
      // LATER: support interrupting the homing process
      break;
    case HOMING_DRIVE:
      // LATER: support interrupting the homing process
      break;
    case HOME:
      currentState = DEPLOY_START;
      break;
    case DEPLOY_START:
      // LATER: support interrupting the deploy process
      break;
    case DEPLOYING:
      // LATER: support interrupting the deploy process
      break;
    case DEPLOYED:
      currentState = HOMING_LATCH;
      break;
    }
  } else {
    digitalWrite(LED_BUILTIN, LOW);
  }

  switch (currentState) {
  case HOME:
    // nothing to do here really
    break;
  case DEPLOYED:
    // nothing to do here really
    break;

    // HOMING_LATCH means we are going to drive the LATCH motor until the
    // LATCH switch is closed
  case HOMING_LATCH: {
    if (latchSwitch) {
      stopAllMotors();
      currentState = HOMING_DRIVE;
    } else {
      turnLatchMotor();
    }
    break;
  }

    // HOMING_DRIVE means we are going to drive the DRIVE motor until the HOME
    // switch is closed
  case HOMING_DRIVE: {
    if (homeSwitch) {
      stopAllMotors();
      currentState = HOME;
    } else {
      turnDriveMotor();
    }
    break;
  }

  // DEPLOY_START means the latch switch is still set, we will run the latch
  // motor until its unset then move to DEPLOYING, where we wait for it to
  // home again LATER: could there be an issue where we interrupt the deploy
  // process and the latch switch stops past the pin and before the latch
  // switch? that would mean on the next deploy we would not make a full
  // rotation and therefore not deploy correctly. this would be bad because
  // the states would then be misaligned should be easy to fix by having a
  // HOME LATCH FOR DEPLOY state just not gonna worry about it right now
  case DEPLOY_START: {
    if (!latchSwitch) {
      stopAllMotors();
      currentState = DEPLOYING;
    } else {
      turnLatchMotor();
    }
    break;
  }

  // DEPLOYING means we are driving the latch motor until it homes again
  // this means that it has made a full rotation since the deploy started
  case DEPLOYING: {
    if (latchSwitch) {
      stopAllMotors();
      currentState = DEPLOYED;
    } else {
      turnLatchMotor();
    }
    break;
  }
  }
}
