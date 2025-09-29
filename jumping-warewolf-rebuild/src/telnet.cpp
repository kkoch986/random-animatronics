#include "telnet.h"
#include "config.h"

TelnetController *TelnetController::instance = nullptr;

TelnetController::TelnetController() : dmxController(nullptr), stateManager(nullptr) {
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

void TelnetController::setDMXController(DMXController *controller) {
  dmxController = controller;
}

void TelnetController::setStateManager(StateManager *manager) {
  stateManager = manager;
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

const char* TelnetController::getStateName(State state) {
  switch (state) {
    case HOMING_LATCH: return "HOMING_LATCH";
    case HOMING_DRIVE: return "HOMING_DRIVE";
    case HOME: return "HOME";
    case DEPLOY_START: return "DEPLOY_START";
    case DEPLOYING: return "DEPLOYING";
    case DEPLOYED: return "DEPLOYED";
    default: return "UNKNOWN";
  }
}

void TelnetController::printState() {
  telnet.println("State Information:");
  
  if (stateManager) {
    telnet.printf("  Current State:  %s\n", getStateName(stateManager->getCurrentState()));
  } else {
    telnet.println("  Current State:  StateManager not available");
  }
  
  telnet.printf("  Home Switch:    %s\n",
                digitalRead(HOME_SWITCH_PIN) == LOW ? "PRESSED" : "RELEASED");
  telnet.printf("  Latch Switch:   %s\n",
                digitalRead(LATCH_SWITCH_PIN) == LOW ? "PRESSED" : "RELEASED");
  telnet.printf("  Trigger Switch: %s\n", digitalRead(TRIGGER_SWITCH_PIN) == LOW
                                              ? "PRESSED"
                                              : "RELEASED");
  telnet.println();
}

void TelnetController::printHelp() {
  telnet.println("Available commands:");
  telnet.println("  restart - restart the device");
  telnet.println("  dmx - show DMX status and data");
  telnet.println("  dmxall - show all 512 DMX channels in hex format");
  telnet.println("  state - output state information about the switches and motors");
  telnet.println("  status - detailed animatronic status including current state");
  telnet.println("  deploy - trigger deployment sequence");
  telnet.println("  home - trigger homing sequence");
  telnet.println("  help - print this help message");
  telnet.println();
}

void TelnetController::handleInput(String str) {
  str.trim();

  if (str == "restart") {
    ESP.restart();
  } else if (str == "help") {
    printHelp();
  } else if (str == "state") {
    printState();
  } else if (str == "dmx") {
    if (!dmxController) {
      telnet.println("DMX controller not available");
      return;
    }

    unsigned long now = millis();
    uint8_t dmxOffset = dmxController->getDMXOffset();

    if (dmxController->isConnected()) {
      telnet.printf("DMX is connected (last update: %lu ms ago)\n",
                    now - dmxController->getLastUpdate());
    } else {
      telnet.println("DMX is not connected - showing last received data:");
    }
    telnet.printf("DMX Channel: %d\n", dmxOffset + 1);
    telnet.println();

    const byte *data = dmxController->getData();
    int dataSize = dmxController->getDataSize();

    if (dmxOffset < dataSize) {
      uint8_t value = data[dmxOffset];
      telnet.printf("Control Value: 0x%02X (%3d)\n", value, value);
      telnet.printf("Command: %s\n", value < 255 ? "HOME" : "DEPLOY");
    } else {
      telnet.println("Control Value: No Data");
      telnet.println("Command: No Data");
    }
    telnet.println();

  } else if (str == "dmxall") {
    if (!dmxController) {
      telnet.println("DMX controller not available");
      return;
    }

    const byte *data = dmxController->getData();
    int dataSize = dmxController->getDataSize();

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
  } else if (str == "deploy") {
    if (!stateManager) {
      telnet.println("StateManager not available");
      return;
    }
    stateManager->deploy();
    telnet.println("Deploy command sent");
  } else if (str == "home") {
    if (!stateManager) {
      telnet.println("StateManager not available");
      return;
    }
    stateManager->home();
    telnet.println("Home command sent");
  } else if (str == "status") {
    if (!stateManager) {
      telnet.println("StateManager not available");
      return;
    }
    telnet.println("Animatronic Status:");
    telnet.printf("  Current State: %s\n", getStateName(stateManager->getCurrentState()));
    telnet.printf("  Raw Switch States:\n");
    telnet.printf("    Home:    %s (pin %d)\n", digitalRead(HOME_SWITCH_PIN) == LOW ? "LOW" : "HIGH", HOME_SWITCH_PIN);
    telnet.printf("    Latch:   %s (pin %d)\n", digitalRead(LATCH_SWITCH_PIN) == LOW ? "LOW" : "HIGH", LATCH_SWITCH_PIN);
    telnet.printf("    Trigger: %s (pin %d)\n", digitalRead(TRIGGER_SWITCH_PIN) == LOW ? "LOW" : "HIGH", TRIGGER_SWITCH_PIN);
    telnet.println();
  } else {
    telnet.printf("unknown command '%s'\n\n", str.c_str());
    printHelp();
  }
}
