#include "ble_controller.h"
#include <Arduino.h>

// commands adapted from
// https://github.com/user154lt/ELK-BLEDOM-Command-Util/blob/main/CommandUtils.kt

BLEController::BLEController()
    : connectionState(BLEConnectionState::DISCONNECTED), targetDevice(nullptr),
      bleClient(nullptr), characteristic(nullptr), clientCallbacks(this),
      scanCallbacks(this), _deviceFound(false) {}

BLEController::~BLEController() {
  if (bleClient) {
    if (bleClient->isConnected()) {
      bleClient->disconnect();
    }
    NimBLEDevice::deleteClient(bleClient);
  }
}

bool BLEController::initialize() {
  NimBLEDevice::init(DEVICE_HOSTNAME);
  NimBLEDevice::setPower(3);

  NimBLEScan *pScan = NimBLEDevice::getScan();
  pScan->setScanCallbacks(&scanCallbacks, false);
  pScan->setInterval(100);
  pScan->setWindow(100);
  pScan->setActiveScan(true);

  startScanning();
  return true;
}

void BLEController::update() {
  // Handle deferred connection like the original code
  if (_deviceFound && connectionState == BLEConnectionState::SCANNING) {
    _deviceFound = false;
    connectToDevice();
  }
  if (connectionState == BLEConnectionState::CONNECTED &&
      millis() - _lastKeepalive > KEEPALIVE_INTERVAL) {
    _lastKeepalive = millis();

    // Send a harmless command to keep connection alive
    // You could send a status query or a no-op command if the device supports
    // it For now, we'll just check if we can still write
#ifdef ENABLE_DEBUG
    Serial.printf("Sending keepalive command\n");
#endif
    if (characteristic && !characteristic->canWriteNoResponse()) {
#ifdef ENABLE_DEBUG
      Serial.printf(
          "Characteristic no longer writable - connection may be stale\n");
#endif
    }
  }
}

void BLEController::startScanning() {
  if (connectionState == BLEConnectionState::CONNECTED) {
    return;
  }

  connectionState = BLEConnectionState::SCANNING;
  NimBLEScan *pScan = NimBLEDevice::getScan();
  pScan->start(SCAN_TIME_MS, false, true);
#ifdef ENABLE_DEBUG
  Serial.printf("Scanning for ELK-BLEDOM devices...\n");
#endif
}

bool BLEController::connectToDevice() {
  if (!targetDevice) {
    return false;
  }

  connectionState = BLEConnectionState::CONNECTING;
#ifdef ENABLE_DEBUG
  Serial.printf("Attempting to connect to device...\n");
#endif

  NimBLEClient *pClient = nullptr;

  // Check if we have a client we should reuse first
  if (NimBLEDevice::getCreatedClientCount()) {
    pClient = NimBLEDevice::getClientByPeerAddress(targetDevice->getAddress());
    if (pClient) {
      if (!pClient->connect(targetDevice, false)) {
#ifdef ENABLE_DEBUG
        Serial.printf("Reconnect failed\n");
#endif
        connectionState = BLEConnectionState::DISCONNECTED;
        startScanning();
        return false;
      }
#ifdef ENABLE_DEBUG
      Serial.printf("Reconnected client\n");
#endif
      bleClient = pClient;
    } else {
      pClient = NimBLEDevice::getDisconnectedClient();
      bleClient = pClient;
    }
  }

  // No client to reuse ? Create a new one.
  if (!pClient) {
    if (NimBLEDevice::getCreatedClientCount() >=
        MYNEWT_VAL(BLE_MAX_CONNECTIONS)) {
#ifdef ENABLE_DEBUG
      Serial.printf("Max clients reached - no more connections available\n");
#endif
      connectionState = BLEConnectionState::DISCONNECTED;
      return false;
    }

    pClient = NimBLEDevice::createClient();
#ifdef ENABLE_DEBUG
    Serial.printf("New client created\n");
#endif

    pClient->setClientCallbacks(&clientCallbacks, false);
    pClient->setConnectionParams(12, 12, 0, 150);
    pClient->setConnectTimeout(CONNECT_TIMEOUT_MS);

    if (!pClient->connect(targetDevice)) {
      NimBLEDevice::deleteClient(pClient);
#ifdef ENABLE_DEBUG
      Serial.printf("Failed to connect, deleted client\n");
#endif
      connectionState = BLEConnectionState::DISCONNECTED;
      startScanning();
      return false;
    }

    bleClient = pClient;
  }

#ifdef ENABLE_DEBUG
  //  Verify connection and get service / characteristic
  Serial.printf("Connected to: %s RSSI: %d\n",
                bleClient->getPeerAddress().toString().c_str(),
                bleClient->getRssi());
#endif

  NimBLERemoteService *pSvc = bleClient->getService(SERVICE_UUID);
  if (pSvc) {
    characteristic = pSvc->getCharacteristic(CHARACTERISTIC_UUID);
    if (characteristic && characteristic->canWriteNoResponse()) {
      connectionState = BLEConnectionState::CONNECTED;
#ifdef ENABLE_DEBUG
      Serial.printf("Successfully connected and ready for commands\n");
#endif
      return true;
    }
  }

#ifdef ENABLE_DEBUG
  Serial.printf("ELK-BLEDOM service/characteristic not found\n");
#endif
  connectionState = BLEConnectionState::DISCONNECTED;
  startScanning();
  return false;
}

bool BLEController::sendCommand(const uint8_t *cmd, size_t length) {
  if (connectionState != BLEConnectionState::CONNECTED || !characteristic) {
#ifdef ENABLE_DEBUG
    Serial.printf("Cannot send command: not connected\n");
#endif
    return false;
  }

  if (!characteristic->writeValue(cmd, length, false)) {
#ifdef ENABLE_DEBUG
    Serial.printf("Failed to write command\n");
#endif
    return false;
  }

#ifdef ENABLE_DEBUG
  Serial.printf("Command sent successfully\n");
#endif
  return true;
}

bool BLEController::sendPowerCommand(bool powerOn) {
  uint8_t cmd[] = {0x7E, 0x00, 0x04, powerOn ? 0x01 : 0x00, 0x00, 0x00,
                   0x00, 0x00, 0xEF};
  return sendCommand(cmd, sizeof(cmd));
}

bool BLEController::sendColorCommand(uint8_t red, uint8_t green, uint8_t blue) {
  uint8_t cmd[] = {0x7E, 0x07, 0x05, 0x03, red, green, blue, 0x10, 0xEF};
  return sendCommand(cmd, sizeof(cmd));
}

bool BLEController::sendBrightnessCommand(uint8_t brightness) {
  uint8_t cmd[] = {0x7E, 0x04, 0x01, brightness, 0xFF, 0xFF, 0xFF, 0x00, 0xEF};
  return sendCommand(cmd, sizeof(cmd));
}

bool BLEController::sendSpeedCommand(uint8_t speed) {
  uint8_t cmd[] = {0x7E, 0x04, 0x02, speed, 0xFF, 0xFF, 0xFF, 0x00, 0xEF};
  return sendCommand(cmd, sizeof(cmd));
}

bool BLEController::sendPatternCommand(LightPattern pattern) {
  uint8_t cmd[] = {0x7E, 0x05, 0x03, (uint8_t)((uint8_t)pattern + 128),
                   0x03, 0xFF, 0xFF, 0x00,
                   0xEF};
  return sendCommand(cmd, sizeof(cmd));
}

// Callback implementations
void BLEController::ClientCallbacks::onConnect(NimBLEClient *pClient) {
#ifdef ENABLE_DEBUG
  Serial.printf("Client connected\n");
#endif
}

void BLEController::ClientCallbacks::onDisconnect(NimBLEClient *pClient,
                                                  int reason) {
#ifdef ENABLE_DEBUG
  Serial.printf("Client disconnected, reason = %d\n", reason);
#endif
  controller->connectionState = BLEConnectionState::DISCONNECTED;
  controller->characteristic = nullptr;
  controller->startScanning();
}

void BLEController::ScanCallbacks::onResult(
    const NimBLEAdvertisedDevice *advertisedDevice) {
#ifdef ENABLE_DEBUG
  Serial.printf("Advertised Device found: %s\n",
                advertisedDevice->toString().c_str());
#endif

  if (advertisedDevice->isAdvertisingService(NimBLEUUID(SERVICE_UUID)) ||
      advertisedDevice->getName().find("ELK-BLEDOM") != std::string::npos ||
      advertisedDevice->getName().find("BLEDOM") != std::string::npos) {

#ifdef ENABLE_DEBUG
    Serial.printf("Found Our Service\n");
#endif
    NimBLEDevice::getScan()->stop();
    controller->targetDevice = advertisedDevice;
    controller->_deviceFound = true; // Set flag for deferred connection
  }
}

void BLEController::ScanCallbacks::onScanEnd(const NimBLEScanResults &results,
                                             int reason) {
#ifdef ENABLE_DEBUG
  Serial.printf("Scan Ended, reason: %d, device count: %d\n", reason,
                results.getCount());
#endif

  // Don't automatically restart scan if we found a device or are connected
  if (controller->connectionState == BLEConnectionState::SCANNING &&
      !controller->_deviceFound &&
      controller->connectionState != BLEConnectionState::CONNECTED) {
#ifdef ENABLE_DEBUG
    Serial.printf("Restarting scan...\n");
#endif
    controller->startScanning();
  }
}
