#include "telnet.h"
#include "config.h"
#include "dmx.h"

TelnetController *TelnetController::instance = nullptr;

TelnetController::TelnetController()
    : bleController(nullptr), dmxController(nullptr) {
  instance = this;
}

bool TelnetController::begin() {
  telnet.onConnect(onConnect);
  telnet.onConnectionAttempt(onConnectionAttempt);
  telnet.onReconnect(onReconnect);
  telnet.onDisconnect(onDisconnect);
  telnet.onInputReceived(onInput);
  bool connected = telnet.begin();
#ifdef ENABLE_DEBUG
  Serial.print("\nTelnet: ");
  if (connected) {
    Serial.println("running");
  } else {
    Serial.println("error.");
  }
#endif
  return connected;
}

void TelnetController::loop() { telnet.loop(); }

void TelnetController::setBLEController(BLEController *controller) {
  bleController = controller;
}

void TelnetController::setDMXController(DMXController *controller) {
  dmxController = controller;
}

void TelnetController::onConnect(String ip) {
  if (instance)
    instance->handleConnect(ip);
}

void TelnetController::onDisconnect(String ip) {
  if (instance)
    instance->handleDisconnect(ip);
}

void TelnetController::onReconnect(String ip) {
  if (instance)
    instance->handleReconnect(ip);
}

void TelnetController::onConnectionAttempt(String ip) {
  if (instance)
    instance->handleConnectionAttempt(ip);
}

void TelnetController::onInput(String str) {
  if (instance)
    instance->handleInput(str);
}

void TelnetController::handleConnect(String ip) {
#ifdef ENABLE_DEBUG
  Serial.print("- Telnet: ");
  Serial.print(ip);
  Serial.println(" connected");
#endif

  telnet.println("\nWelcome " + telnet.getIP());
  telnet.println("(Use ^] + q  to disconnect.)");
}

void TelnetController::handleDisconnect(String ip) {
#ifdef ENABLE_DEBUG
  Serial.print("- Telnet: ");
  Serial.print(ip);
  Serial.println(" disconnected");
#endif
}

void TelnetController::handleReconnect(String ip) {
#ifdef ENABLE_DEBUG
  Serial.print("- Telnet: ");
  Serial.print(ip);
  Serial.println(" reconnected");
#endif
}

void TelnetController::handleConnectionAttempt(String ip) {
#ifdef ENABLE_DEBUG
  Serial.print("- Telnet: ");
  Serial.print(ip);
  Serial.println(" tried to connected");
#endif
}

void TelnetController::printPatterns() {
  telnet.println("Available patterns:");
  telnet.println(
      "  Static colors: red, blue, green, cyan, yellow, purple, white");
  telnet.println("  Color jumping: 3jump, 7jump");
  telnet.println("  Color fading: 3fade, 7fade");
  telnet.println(
      "  Gradual changes: red_gradual, green_gradual, blue_gradual,");
  telnet.println("                   yellow_gradual, cyan_gradual, "
                 "purple_gradual, white_gradual");
  telnet.println(
      "  Cross fades: red_green_fade, red_blue_fade, green_blue_fade");
  telnet.println(
      "  Strobe effects: 7strobe, red_strobe, green_strobe, blue_strobe,");
  telnet.println("                  yellow_strobe, cyan_strobe, purple_strobe, "
                 "white_strobe");
  telnet.println();
}

void TelnetController::printHelp() {
  telnet.println("Available commands:");
  telnet.println("  restart - restart the device");
  telnet.println("  power <on|off> - control device power");
  telnet.println("  color <r> <g> <b> - set RGB color (0-255)");
  telnet.println("  brightness <0-255> - set brightness");
  telnet.println("  pattern <0-28> - set lighting mode. run pattern with no "
                 "arg to see enum values");
  telnet.println("  speed <0-255> - set pattern speed");
  telnet.println("  status - show BLE connection status");
  telnet.println("  dmx - show DMX status and relevant channel data");
  telnet.println("  dmxall - show all 512 DMX channels in hex format");
  telnet.println("  help - print this help message");
  telnet.println();
  telnet.println();
  printPatterns();
}

void TelnetController::handleInput(String str) {
  str.trim();

  if (str == "restart") {
    ESP.restart();
  } else if (str == "help") {
    printHelp();
  } else if (str == "dmx") {
    if (!dmxController) {
      telnet.println("DMX controller not available");
      return;
    }
    
    unsigned long now = millis();
    
    // Show DMX status
    if (dmxController->isConnected()) {
      telnet.printf("DMX is connected (last update: %lu ms ago)\n", 
                   now - dmxController->getLastUpdate());
    } else {
      telnet.println("DMX is not connected - showing last received data:");
    }
    telnet.println();
    
    const byte* data = dmxController->getData();
    int dataSize = dmxController->getDataSize();
    
    // Show relevant channels
    int offset = DMX_OFFSET;
    int relevantCount = 11;
    
    telnet.printf("Relevant Channels (DMX_OFFSET %d to %d):\n", offset + 1, offset + relevantCount);
    telnet.println("Channel Function:");
    telnet.printf("  %3d    Mode        : 0x%02X (%d)\n", offset + 1, 
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_MODE] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_MODE] : 0);
    telnet.printf("  %3d    Speed       : 0x%02X (%d)\n", offset + 2,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_SPEED] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_SPEED] : 0);
    telnet.printf("  %3d    Red         : 0x%02X (%d)\n", offset + 3,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_COLOR_R] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_COLOR_R] : 0);
    telnet.printf("  %3d    Green       : 0x%02X (%d)\n", offset + 4,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_COLOR_G] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_COLOR_G] : 0);
    telnet.printf("  %3d    Blue        : 0x%02X (%d)\n", offset + 5,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_COLOR_B] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_COLOR_B] : 0);
    telnet.printf("  %3d    Brightness  : 0x%02X (%d)\n", offset + 6,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_BRIGHTNESS] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_SET_BRIGHTNESS] : 0);
    telnet.printf("  %3d    Relay 1     : 0x%02X (%d) [%s]\n", offset + 7,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_RELAY_1] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_RELAY_1] : 0,
                 (offset < dataSize && data[offset + (int)DMXChannels::DMX_RELAY_1] >= 127) ? "ON" : "OFF");
    telnet.printf("  %3d    Relay 2     : 0x%02X (%d) [%s]\n", offset + 8,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_RELAY_2] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_RELAY_2] : 0,
                 (offset < dataSize && data[offset + (int)DMXChannels::DMX_RELAY_2] >= 127) ? "ON" : "OFF");
    telnet.printf("  %3d    Ext LED R   : 0x%02X (%d)\n", offset + 9,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_EXT_LED_R] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_EXT_LED_R] : 0);
    telnet.printf("  %3d    Ext LED G   : 0x%02X (%d)\n", offset + 10,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_EXT_LED_G] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_EXT_LED_G] : 0);
    telnet.printf("  %3d    Ext LED B   : 0x%02X (%d)\n", offset + 11,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_EXT_LED_B] : 0,
                 offset < dataSize ? data[offset + (int)DMXChannels::DMX_EXT_LED_B] : 0);
    
    telnet.println();
    
    // Show timing information
    telnet.println("BLE Command Throttling Status:");
    telnet.printf("  Color       : last sent %lu ms ago (interval: 50ms)\n", 
                 dmxController->getLastColorUpdate() > 0 ? now - dmxController->getLastColorUpdate() : 0);
    telnet.printf("  Pattern     : last sent %lu ms ago (interval: 100ms)\n", 
                 dmxController->getLastPatternUpdate() > 0 ? now - dmxController->getLastPatternUpdate() : 0);
    telnet.printf("  Brightness  : last sent %lu ms ago (interval: 25ms)\n", 
                 dmxController->getLastBrightnessUpdate() > 0 ? now - dmxController->getLastBrightnessUpdate() : 0);
    telnet.printf("  Speed       : last sent %lu ms ago (interval: 25ms)\n", 
                 dmxController->getLastSpeedUpdate() > 0 ? now - dmxController->getLastSpeedUpdate() : 0);
    telnet.printf("  Relay 1     : last sent %lu ms ago (interval: 100ms)\n", 
                 dmxController->getLastRelay1Update() > 0 ? now - dmxController->getLastRelay1Update() : 0);
    telnet.printf("  Relay 2     : last sent %lu ms ago (interval: 100ms)\n", 
                 dmxController->getLastRelay2Update() > 0 ? now - dmxController->getLastRelay2Update() : 0);
    telnet.printf("  Ext LED     : last sent %lu ms ago (interval: 50ms)\n", 
                 dmxController->getLastExtLedUpdate() > 0 ? now - dmxController->getLastExtLedUpdate() : 0);
    
    telnet.println();
  } else if (str == "dmxall") {
    if (!dmxController) {
      telnet.println("DMX controller not available");
      return;
    }
    
    const byte* data = dmxController->getData();
    int dataSize = dmxController->getDataSize();
    
    // Show all 512 channels in a compact format
    telnet.println("All 512 DMX Channels (Hex):");
    telnet.println("     00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F");
    telnet.println("   +-----------------------------------------------");
    
    for (int row = 0; row < 32; row++) {
      telnet.printf("%02X | ", row * 16);
      for (int col = 0; col < 16; col++) {
        int channel = row * 16 + col;
        if (channel < dataSize) {
          telnet.printf("%02X ", data[channel]);
        } else {
          telnet.print("00 ");
        }
      }
      telnet.printf("  (%d-%d)\n", row * 16 + 1, row * 16 + 16);
    }
    
    telnet.println();
  } else if (str == "status") {
    if (!bleController) {
      telnet.println("BLE controller not available");
      return;
    }
    BLEConnectionState state = bleController->getConnectionState();
    const char *stateStr;
    switch (state) {
    case BLEConnectionState::DISCONNECTED:
      stateStr = "DISCONNECTED";
      break;
    case BLEConnectionState::SCANNING:
      stateStr = "SCANNING";
      break;
    case BLEConnectionState::CONNECTING:
      stateStr = "CONNECTING";
      break;
    case BLEConnectionState::CONNECTED:
      stateStr = "CONNECTED";
      break;
    default:
      stateStr = "UNKNOWN";
      break;
    }
    telnet.printf("BLE Status: %s\n", stateStr);
  } else if (str.startsWith("power ")) {
    if (!bleController) {
      telnet.println("BLE controller not available");
      return;
    }
    String param = str.substring(6);
    param.trim();
    if (param == "on") {
      if (bleController->sendPowerCommand(true)) {
        telnet.println("Power ON sent");
      } else {
        telnet.println("Failed to send power command - not connected");
      }
    } else if (param == "off") {
      if (bleController->sendPowerCommand(false)) {
        telnet.println("Power OFF sent");
      } else {
        telnet.println("Failed to send power command - not connected");
      }
    } else {
      telnet.println("Usage: power <on|off>");
    }
  } else if (str.startsWith("color ")) {
    if (!bleController) {
      telnet.println("BLE controller not available");
      return;
    }
    int r, g, b;
    if (sscanf(str.c_str(), "color %d %d %d", &r, &g, &b) == 3) {
      if (r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
        if (bleController->sendColorCommand(r, g, b)) {
          telnet.printf("Color RGB(%d,%d,%d) sent\n", r, g, b);
        } else {
          telnet.println("Failed to send color command - not connected");
        }
      } else {
        telnet.println("RGB values must be 0-255");
      }
    } else {
      telnet.println("Usage: color <r> <g> <b>");
    }
  } else if (str.startsWith("speed ")) {
    if (!bleController) {
      telnet.println("BLE controller not available");
      return;
    }
    int speed;
    if (sscanf(str.c_str(), "speed %d", &speed) == 1) {
      if (speed >= 0 && speed <= 255) {
        if (bleController->sendSpeedCommand(speed)) {
          telnet.printf("speed %d sent\n", speed);
        } else {
          telnet.println("Failed to send speed command - not connected");
        }
      } else {
        telnet.println("speed must be 0-255");
      }
    } else {
      telnet.println("Usage: speed <0-255>");
    }
  } else if (str.startsWith("brightness ")) {
    if (!bleController) {
      telnet.println("BLE controller not available");
      return;
    }
    int brightness;
    if (sscanf(str.c_str(), "brightness %d", &brightness) == 1) {
      if (brightness >= 0 && brightness <= 255) {
        if (bleController->sendBrightnessCommand(brightness)) {
          telnet.printf("Brightness %d sent\n", brightness);
        } else {
          telnet.println("Failed to send brightness command - not connected");
        }
      } else {
        telnet.println("Brightness must be 0-255");
      }
    } else {
      telnet.println("Usage: brightness <0-255>");
    }
  } else if (str.startsWith("pattern")) {
    if (!bleController) {
      telnet.println("BLE controller not available");
      return;
    }
    if (str.length() == 7) {
      telnet.println("Usage: pattern <name>");
      printPatterns();
      return;
    }
    String param = str.substring(8);
    param.trim();
    param.toLowerCase();

    LightPattern pattern;
    bool validPattern = true;

    if (param == "static_red" || param == "red")
      pattern = LightPattern::STATIC_RED;
    else if (param == "static_blue" || param == "blue")
      pattern = LightPattern::STATIC_BLUE;
    else if (param == "static_green" || param == "green")
      pattern = LightPattern::STATIC_GREEN;
    else if (param == "static_cyan" || param == "cyan")
      pattern = LightPattern::STATIC_CYAN;
    else if (param == "static_yellow" || param == "yellow")
      pattern = LightPattern::STATIC_YELLOW;
    else if (param == "static_purple" || param == "purple")
      pattern = LightPattern::STATIC_PURPLE;
    else if (param == "static_white" || param == "white")
      pattern = LightPattern::STATIC_WHITE;
    else if (param == "three_color_jump" || param == "3jump")
      pattern = LightPattern::THREE_COLOR_JUMP;
    else if (param == "seven_color_jump" || param == "7jump")
      pattern = LightPattern::SEVEN_COLOR_JUMP;
    else if (param == "three_color_fade" || param == "3fade")
      pattern = LightPattern::THREE_COLOR_FADE;
    else if (param == "seven_color_fade" || param == "7fade")
      pattern = LightPattern::SEVEN_COLOR_FADE;
    else if (param == "red_gradual")
      pattern = LightPattern::RED_GRADUAL;
    else if (param == "green_gradual")
      pattern = LightPattern::GREEN_GRADUAL;
    else if (param == "blue_gradual")
      pattern = LightPattern::BLUE_GRADUAL;
    else if (param == "yellow_gradual")
      pattern = LightPattern::YELLOW_GRADUAL;
    else if (param == "cyan_gradual")
      pattern = LightPattern::CYAN_GRADUAL;
    else if (param == "purple_gradual")
      pattern = LightPattern::PURPLE_GRADUAL;
    else if (param == "white_gradual")
      pattern = LightPattern::WHITE_GRADUAL;
    else if (param == "red_green_fade")
      pattern = LightPattern::RED_GREEN_FADE;
    else if (param == "red_blue_fade")
      pattern = LightPattern::RED_BLUE_FADE;
    else if (param == "green_blue_fade")
      pattern = LightPattern::GREEN_BLUE_FADE;
    else if (param == "seven_color_strobe" || param == "7strobe")
      pattern = LightPattern::SEVEN_COLOR_STROBE;
    else if (param == "red_strobe")
      pattern = LightPattern::RED_STROBE;
    else if (param == "green_strobe")
      pattern = LightPattern::GREEN_STROBE;
    else if (param == "blue_strobe")
      pattern = LightPattern::BLUE_STROBE;
    else if (param == "yellow_strobe")
      pattern = LightPattern::YELLOW_STROBE;
    else if (param == "cyan_strobe")
      pattern = LightPattern::CYAN_STROBE;
    else if (param == "purple_strobe")
      pattern = LightPattern::PURPLE_STROBE;
    else if (param == "white_strobe")
      pattern = LightPattern::WHITE_STROBE;
    else {
      validPattern = false;
    }

    if (validPattern) {
      if (bleController->sendPatternCommand(pattern)) {
        telnet.printf("Pattern %s sent\n", param.c_str());
      } else {
        telnet.println("Failed to send pattern command - not connected");
      }
    } else {
      telnet.println("Usage: pattern <name>");
      printPatterns();
    }
  } else {
    telnet.printf("unknown command '%s'\n\n", str.c_str());
    printHelp();
  }
}
