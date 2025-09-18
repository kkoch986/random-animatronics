#include "dmx.h"

DMXController::DMXController()
    : bleController(nullptr), relayController(nullptr), dmxIsConnected(false),
      lastUpdate(0), config(DMX_CONFIG_DEFAULT), numSlots(DMX_PACKET_SIZE),
      red(0), green(0), blue(0), mode(0), brightness(0), speed(0), extLedRed(0),
      extLedGreen(0), extLedBlue(0), lastColorUpdate(0), lastPatternUpdate(0),
      lastBrightnessUpdate(0), lastSpeedUpdate(0), lastRelay1Update(0),
      lastRelay2Update(0), lastExtLedUpdate(0), prevRed(255), prevGreen(255),
      prevBlue(255), prevMode(255), prevBrightness(255), prevSpeed(255),
      prevRelay1(255), prevRelay2(255), prevExtLedRed(255),
      prevExtLedGreen(255), prevExtLedBlue(255) {
  // Initialize personalities array to empty
  personalities[0] = {};
}

void DMXController::setBLEController(BLEController *controller) {
  bleController = controller;
}

void DMXController::setRelayController(RelayController *controller) {
  relayController = controller;
}

void DMXController::begin() {
  // Install the DMX driver
  dmx_driver_install(DMX_NUM, &config, personalities, PERSONALITY_COUNT);

  // Set the communication pins
  dmx_set_pin(DMX_NUM, 21, 20, 10);
}

bool DMXController::isConnected() { return dmxIsConnected; }

void DMXController::loop() {
  dmx_packet_t packet;
  if (dmx_receive(DMX_NUM, &packet, DMX_TIMEOUT_TICK)) {
    unsigned long now = millis();

    switch (packet.err) {
    case DMX_OK: {
      // Data is OK. Now read the packet into the buffer.
      dmx_read(DMX_NUM, data, packet.size);
      dmxIsConnected = true;
      lastUpdate = now;

      byte _mode = data[(int)DMXChannels::DMX_SET_MODE + DMX_OFFSET];
      byte _speed = data[(int)DMXChannels::DMX_SET_SPEED + DMX_OFFSET];
      byte _brightness =
          data[(int)DMXChannels::DMX_SET_BRIGHTNESS + DMX_OFFSET];
      byte _red = data[(int)DMXChannels::DMX_SET_COLOR_R + DMX_OFFSET];
      byte _green = data[(int)DMXChannels::DMX_SET_COLOR_G + DMX_OFFSET];
      byte _blue = data[(int)DMXChannels::DMX_SET_COLOR_B + DMX_OFFSET];
      byte relay1 = data[(int)DMXChannels::DMX_RELAY_1 + DMX_OFFSET];
      byte relay2 = data[(int)DMXChannels::DMX_RELAY_2 + DMX_OFFSET];
      byte _extLedRed = data[(int)DMXChannels::DMX_EXT_LED_R + DMX_OFFSET];
      byte _extLedGreen = data[(int)DMXChannels::DMX_EXT_LED_G + DMX_OFFSET];
      byte _extLedBlue = data[(int)DMXChannels::DMX_EXT_LED_B + DMX_OFFSET];

      // Only send BLE commands if enough time has passed and values have
      // changed
      if (_mode != prevMode && shouldUpdatePattern(now)) {
        mode = _mode;
        prevMode = _mode;
        lastPatternUpdate = now;
        if (bleController && bleController->isConnected()) {
          bleController->sendPatternCommand((LightPattern)mode);
          if (mode == DMX_MODE_CUSTOM_COLOR) {
            // if we are switching to custom color mode, send the current color
            bleController->sendColorCommand(red, green, blue);
          }
        }
      }

      if (_speed != prevSpeed && shouldUpdateSpeed(now)) {
        speed = _speed;
        prevSpeed = _speed;
        lastSpeedUpdate = now;
        if (bleController && bleController->isConnected()) {
          bleController->sendSpeedCommand(speed);
        }
      }

      if (_brightness != prevBrightness && shouldUpdateBrightness(now)) {
        brightness = _brightness;
        prevBrightness = _brightness;
        lastBrightnessUpdate = now;
        if (bleController && bleController->isConnected()) {
          bleController->sendBrightnessCommand(brightness);
        }
      }

      // Handle color changes with throttling
      bool colorChanged = false;
      if (_red != prevRed) {
        red = _red;
        prevRed = _red;
        colorChanged = true;
      }
      if (_green != prevGreen) {
        green = _green;
        prevGreen = _green;
        colorChanged = true;
      }
      if (_blue != prevBlue) {
        blue = _blue;
        prevBlue = _blue;
        colorChanged = true;
      }

      // Only send color command if changed, throttled, and in custom color mode
      if (colorChanged && shouldUpdateColor(now) &&
          mode == DMX_MODE_CUSTOM_COLOR) {
        lastColorUpdate = now;
        if (bleController && bleController->isConnected()) {
          bleController->sendColorCommand(red, green, blue);
        }
      }

      // Handle relay changes with throttling
      if (relay1 != prevRelay1) {
        prevRelay1 = relay1;
        lastRelay1Update = now;
        if (relayController) {
          if (relay1 < 127) {
            relayController->relayOff(1);
          } else {
            relayController->relayOn(1);
          }
        }
      }

      if (relay2 != prevRelay2) {
        prevRelay2 = relay2;
        lastRelay2Update = now;
        if (relayController) {
          if (relay2 < 127) {
            relayController->relayOff(2);
          } else {
            relayController->relayOn(2);
          }
        }
      }

      // Handle external LED changes with throttling
      bool extLedChanged = false;
      if (_extLedRed != prevExtLedRed) {
        extLedRed = _extLedRed;
        prevExtLedRed = _extLedRed;
        extLedChanged = true;
      }
      if (_extLedGreen != prevExtLedGreen) {
        extLedGreen = _extLedGreen;
        prevExtLedGreen = _extLedGreen;
        extLedChanged = true;
      }
      if (_extLedBlue != prevExtLedBlue) {
        extLedBlue = _extLedBlue;
        prevExtLedBlue = _extLedBlue;
        extLedChanged = true;
      }

      // For external LEDs, you could add logic here to control additional LED
      // strips or send to a different BLE device if available
      if (extLedChanged) {
        lastExtLedUpdate = now;
        // LATER: make some controller for this?
        analogWrite(EXT_LED_R_PIN, extLedRed);
        analogWrite(EXT_LED_G_PIN, extLedGreen);
        analogWrite(EXT_LED_B_PIN, extLedBlue);
      }

      break;
    }
    case DMX_ERR_TIMEOUT:
      if (dmxIsConnected) {
        dmxIsConnected = false;
      }
      break;

    case DMX_ERR_IMPROPER_SLOT:
      // Handle improper slot error
      break;

    case DMX_ERR_UART_OVERFLOW:
      // Handle UART overflow error
      break;

    case DMX_ERR_NOT_ENOUGH_SLOTS:
      // Update expected packet size
      numSlots = packet.size;
      break;
    }
  } else if (dmxIsConnected) {
    // Check for DMX timeout
    if (millis() - lastUpdate > 5000) { // 5 second timeout
      dmxIsConnected = false;
    }
  }
}

const byte *DMXController::getData() const { return data; }

int DMXController::getDataSize() const { return numSlots; }

unsigned long DMXController::getLastUpdate() const { return lastUpdate; }

bool DMXController::shouldUpdateColor(unsigned long now) {
  return (now - lastColorUpdate) >= COLOR_UPDATE_INTERVAL;
}

bool DMXController::shouldUpdatePattern(unsigned long now) {
  return (now - lastPatternUpdate) >= PATTERN_UPDATE_INTERVAL;
}

bool DMXController::shouldUpdateBrightness(unsigned long now) {
  return (now - lastBrightnessUpdate) >= OTHER_UPDATE_INTERVAL;
}

bool DMXController::shouldUpdateSpeed(unsigned long now) {
  return (now - lastSpeedUpdate) >= OTHER_UPDATE_INTERVAL;
}

unsigned long DMXController::getLastColorUpdate() const {
  return lastColorUpdate;
}

unsigned long DMXController::getLastPatternUpdate() const {
  return lastPatternUpdate;
}

unsigned long DMXController::getLastBrightnessUpdate() const {
  return lastBrightnessUpdate;
}

unsigned long DMXController::getLastSpeedUpdate() const {
  return lastSpeedUpdate;
}

unsigned long DMXController::getLastRelay1Update() const {
  return lastRelay1Update;
}

unsigned long DMXController::getLastRelay2Update() const {
  return lastRelay2Update;
}

unsigned long DMXController::getLastExtLedUpdate() const {
  return lastExtLedUpdate;
}
