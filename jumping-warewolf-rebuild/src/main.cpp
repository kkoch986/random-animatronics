#include "config.h"
#include "dmx.h"
#include "state_manager.h"
#include "telnet.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>

WiFiManager wm;
DMXController dmxController;
TelnetController telnetController;
StateManager stateManager;

uint8_t readDMXAddress() {
  uint8_t dmxOffset = 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_1) == LOW ? 1 : 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_2) == LOW ? 2 : 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_3) == LOW ? 4 : 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_4) == LOW ? 8 : 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_5) == LOW ? 16 : 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_6) == LOW ? 32 : 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_7) == LOW ? 64 : 0;
  dmxOffset |= digitalRead(DMX_ADDR_PIN_8) == LOW ? 128 : 0;

#ifdef ENABLE_DEBUG
  Serial.println("DMX Address Pins initialized");
  Serial.println(digitalRead(DMX_ADDR_PIN_1));
  Serial.println(digitalRead(DMX_ADDR_PIN_2));
  Serial.println(digitalRead(DMX_ADDR_PIN_3));
  Serial.println(digitalRead(DMX_ADDR_PIN_4));
  Serial.println(digitalRead(DMX_ADDR_PIN_5));
  Serial.println(digitalRead(DMX_ADDR_PIN_6));
  Serial.println(digitalRead(DMX_ADDR_PIN_7));
  Serial.println(digitalRead(DMX_ADDR_PIN_8));
  Serial.print("DMX Offset: ");
  Serial.println(dmxOffset);
#endif
  return dmxOffset;
}

void setupPins() {
  // Set up and begin the DMX Controller
  pinMode(DMX_ADDR_PIN_1, INPUT_PULLUP);
  pinMode(DMX_ADDR_PIN_2, INPUT_PULLUP);
  pinMode(DMX_ADDR_PIN_3, INPUT_PULLUP);
  pinMode(DMX_ADDR_PIN_4, INPUT_PULLUP);
  pinMode(DMX_ADDR_PIN_5, INPUT_PULLUP);
  pinMode(DMX_ADDR_PIN_6, INPUT_PULLUP);
  pinMode(DMX_ADDR_PIN_7, INPUT_PULLUP);
  pinMode(DMX_ADDR_PIN_8, INPUT_PULLUP);

  // set up the control switch pins
  pinMode(HOME_SWITCH_PIN, INPUT_PULLUP);
  pinMode(LATCH_SWITCH_PIN, INPUT_PULLUP);
  pinMode(TRIGGER_SWITCH_PIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);

  // motor control pins
  pinMode(MOTOR_CONTROLLER_PIN_1, OUTPUT);
  pinMode(MOTOR_CONTROLLER_PIN_2, OUTPUT);
  pinMode(MOTOR_CONTROLLER_PIN_3, OUTPUT);
  pinMode(MOTOR_CONTROLLER_PIN_4, OUTPUT);
  digitalWrite(MOTOR_CONTROLLER_PIN_1, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_2, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_3, LOW);
  digitalWrite(MOTOR_CONTROLLER_PIN_4, LOW);
}

void setup() {
#ifdef ENABLE_DEBUG
  Serial.begin(115200);
#endif

  setupPins();

  /* while (true) { */
  /*   digitalWrite(MOTOR_CONTROLLER_PIN_1, digitalRead(DMX_ADDR_PIN_1)); */
  /*   digitalWrite(MOTOR_CONTROLLER_PIN_2, digitalRead(DMX_ADDR_PIN_2)); */
  /*   digitalWrite(MOTOR_CONTROLLER_PIN_3, digitalRead(DMX_ADDR_PIN_3)); */
  /*   digitalWrite(MOTOR_CONTROLLER_PIN_4, digitalRead(DMX_ADDR_PIN_4)); */
  /*   if (digitalRead(LATCH_SWITCH_PIN) == LOW) { */
  /*     digitalWrite(LED_BUILTIN, HIGH); */
  /*   } else { */
  /*     digitalWrite(LED_BUILTIN, LOW); */
  /*   } */

  /*   delay(10); */
  /* } */

  // TODO: allow the device to work with no network connection
  dmxController.setDMXOffset(readDMXAddress());
  dmxController.begin();
  WiFi.setHostname(DEVICE_HOSTNAME);
  bool res = wm.autoConnect(DEVICE_HOSTNAME);
  // LATER: idk do something if this fails
  if (!res) {
#ifdef ENABLE_DEBUG
    Serial.println("Failed to connect");
#endif
  }

  telnetController.setDMXController(&dmxController);
  telnetController.begin();

  stateManager.setup();
}

void loop() {
  // TODO: OTA updates
  dmxController.loop();
  telnetController.loop();
  stateManager.loop();
}
