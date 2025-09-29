#include "config.h"
#include "dmx.h"
#include "state_manager.h"
#include "telnet.h"
#include <Arduino.h>
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <WiFiManager.h>

WiFiManager wm;
DMXController dmxController;
TelnetController telnetController;
StateManager stateManager;

uint8_t readDMXAddress() {
  // So i accidentally sealed up the device without setting the switches
  // correctly just gonna hardcode this for now
#ifdef HARDCODE_DMX_OFFSET
  return HARDCODE_DMX_OFFSET;
#endif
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

void setupOTA() {
  ArduinoOTA.setHostname(DEVICE_HOSTNAME);
  ArduinoOTA.onStart([]() {
#ifdef ENABLE_DEBUG
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else {
      type = "filesystem";
    }
    Serial.println("Start updating " + type);
#endif
  });
  ArduinoOTA.onEnd([]() {
#ifdef ENABLE_DEBUG
    Serial.println("\nEnd");
#endif
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
#ifdef ENABLE_DEBUG
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
#endif
  });
  ArduinoOTA.onError([](ota_error_t error) {
#ifdef ENABLE_DEBUG
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) {
      Serial.println("Auth Failed");
    } else if (error == OTA_BEGIN_ERROR) {
      Serial.println("Begin Failed");
    } else if (error == OTA_CONNECT_ERROR) {
      Serial.println("Connect Failed");
    } else if (error == OTA_RECEIVE_ERROR) {
      Serial.println("Receive Failed");
    } else if (error == OTA_END_ERROR) {
      Serial.println("End Failed");
    }
#endif
  });
  ArduinoOTA.begin();
}

void setup() {
#ifdef ENABLE_DEBUG
  Serial.begin(115200);
#endif

  setupPins();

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

  setupOTA();

  telnetController.setDMXController(&dmxController);
  telnetController.setStateManager(&stateManager);
  telnetController.begin();

  stateManager.setup();
}

void loop() {
  ArduinoOTA.handle();
  dmxController.loop();

  // Process DMX control commands
  if (dmxController.isConnected()) {
    const byte *data = dmxController.getData();
    int dataSize = dmxController.getDataSize();
    uint8_t dmxOffset = dmxController.getDMXOffset();

    if (dmxOffset < dataSize) {
      stateManager.processDMXCommand(data[dmxOffset]);
    }
  }

  telnetController.loop();
  stateManager.loop();
}
