#include "telnet.h"
#include "config.h"

TelnetController *TelnetController::instance = nullptr;

TelnetController::TelnetController() : dmxController(nullptr) {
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

void TelnetController::printState() {
  telnet.println("State Information:");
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
  telnet.println(
      "  state - output state information about the switches and motors");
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

    if (dmxController->isConnected()) {
      telnet.printf("DMX is connected (last update: %lu ms ago)\n",
                    now - dmxController->getLastUpdate());
    } else {
      telnet.println("DMX is not connected - showing last received data:");
    }
    telnet.printf("DMX Offset: %d\n", dmxController->getDMXOffset());
    telnet.println();

    const byte *data = dmxController->getData();
    int dataSize = dmxController->getDataSize();

    telnet.printf("DMX Data Size: %d channels\n", dataSize);
    telnet.println("First 16 channels:");
    for (int i = 0; i < 16 && i < dataSize; i++) {
      telnet.printf("  Channel %3d: 0x%02X (%d)\n", i + 1, data[i], data[i]);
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
  } else {
    telnet.printf("unknown command '%s'\n\n", str.c_str());
    printHelp();
  }
}
