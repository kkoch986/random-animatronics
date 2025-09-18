#include "config.h"
#include "secrets.h"

#include <Arduino.h>
#include <WiFi.h>

#include "ble_controller.h"
#include "dmx.h"
#include "relay_controller.h"
#include "telnet.h"
#include "wifi_manager.h"


// TODO: clean this up

BLEController bleController;
TelnetController telnetController;
WiFiManager wifiManager;
DMXController dmxController;
RelayController relayController(RELAY_1_PIN, RELAY_2_PIN);

// TODO: telnet commands for debugging DMX

void setup() {
#ifdef ENABLE_DEBUG
  Serial.begin(115200);
#endif

  pinMode(EXT_LED_R_PIN, OUTPUT);
  pinMode(EXT_LED_G_PIN, OUTPUT);
  pinMode(EXT_LED_B_PIN, OUTPUT);

  delay(1 * 1000);

  wifiManager.begin(WIFI_SSID, WIFI_PASSWORD);

  relayController.begin();
  telnetController.setBLEController(&bleController);
  telnetController.setDMXController(&dmxController);
  dmxController.setBLEController(&bleController);
  dmxController.setRelayController(&relayController);

  telnetController.begin();
  dmxController.begin();

  if (!bleController.initialize()) {
#ifdef ENABLE_DEBUG
    Serial.println("Failed to initialize BLE controller");
#endif
  }

  delay(5 * 1000);
}

void loop() {
  telnetController.loop();
  bleController.update();
  dmxController.loop();
}
