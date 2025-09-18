#pragma once

#include <Arduino.h>
#include <esp_dmx.h>

#include "ble_controller.h"
#include "relay_controller.h"

#define DMX_MODE_CUSTOM_COLOR 64

// DMX channels (from DMXOFFSET in config.h)
enum class DMXChannels {
  // different modes, see LightPattern for the different options
  // set to 64 to use a custom color (defined by the first 3 slots)
  DMX_SET_MODE = 0,
  DMX_SET_SPEED = 1,
  DMX_SET_COLOR_R = 2,
  DMX_SET_COLOR_G = 3,
  DMX_SET_COLOR_B = 4,
  DMX_SET_BRIGHTNESS = 5,
  // for the relays, < 127 turns them off, otherwise turns them on
  DMX_RELAY_1 = 6,
  DMX_RELAY_2 = 7,
  DMX_EXT_LED_R = 8,
  DMX_EXT_LED_G = 9,
  DMX_EXT_LED_B = 10,
};

class DMXController {
public:
  DMXController();
  ~DMXController() = default;

  void setBLEController(BLEController *controller);
  void setRelayController(RelayController *controller);
  void begin();
  void loop();

  bool isConnected();

  // Data access methods
  const byte *getData() const;
  int getDataSize() const;
  unsigned long getLastUpdate() const;

  // Timing access methods for debugging
  unsigned long getLastColorUpdate() const;
  unsigned long getLastPatternUpdate() const;
  unsigned long getLastBrightnessUpdate() const;
  unsigned long getLastSpeedUpdate() const;
  unsigned long getLastRelay1Update() const;
  unsigned long getLastRelay2Update() const;
  unsigned long getLastExtLedUpdate() const;

private:
  static const dmx_port_t DMX_NUM = DMX_NUM_0;
  static const int PERSONALITY_COUNT = 0;

  // Time buffering constants (in milliseconds)
  static const unsigned long COLOR_UPDATE_INTERVAL =
      50; // 20 FPS max for color changes
  static const unsigned long PATTERN_UPDATE_INTERVAL =
      100; // 10 FPS max for pattern changes
  static const unsigned long OTHER_UPDATE_INTERVAL =
      25; // 40 FPS max for brightness/speed
  static const unsigned long RELAY_UPDATE_INTERVAL =
      100; // 10 FPS max for relay changes

  BLEController *bleController;
  RelayController *relayController;
  bool dmxIsConnected;
  unsigned long lastUpdate;
  dmx_config_t config;
  dmx_personality_t personalities[1]; // At least one element for empty array
  byte data[DMX_PACKET_SIZE];
  int numSlots;
  uint8_t red, green, blue, mode, brightness, speed;
  uint8_t extLedRed, extLedGreen, extLedBlue;

  // Time buffering variables
  unsigned long lastColorUpdate;
  unsigned long lastPatternUpdate;
  unsigned long lastBrightnessUpdate;
  unsigned long lastSpeedUpdate;
  unsigned long lastRelay1Update;
  unsigned long lastRelay2Update;
  unsigned long lastExtLedUpdate;

  // Previous values for change detection
  uint8_t prevRed, prevGreen, prevBlue, prevMode, prevBrightness, prevSpeed;
  uint8_t prevRelay1, prevRelay2;
  uint8_t prevExtLedRed, prevExtLedGreen, prevExtLedBlue;

  bool shouldUpdateColor(unsigned long now);
  bool shouldUpdatePattern(unsigned long now);
  bool shouldUpdateBrightness(unsigned long now);
  bool shouldUpdateSpeed(unsigned long now);
  bool shouldUpdateRelay1(unsigned long now);
  bool shouldUpdateRelay2(unsigned long now);
  bool shouldUpdateExtLed(unsigned long now);
};
