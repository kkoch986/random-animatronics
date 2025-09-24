#include "dmx.h"
#include "config.h"

DMXController::DMXController()
    : dmxIsConnected(false), lastUpdate(0), config(DMX_CONFIG_DEFAULT),
      numSlots(DMX_PACKET_SIZE), dmxTaskHandle(nullptr), dataMutex(nullptr) {
  personalities[0] = {};
}

void DMXController::begin() {
#ifdef ENABLE_DEBUG
  Serial.println("Installing DMX driver...");
#endif
  dmx_driver_install(DMX_NUM, &config, personalities, PERSONALITY_COUNT);
  dmx_set_pin(DMX_NUM, DMX_PIN_TX, DMX_PIN_RX, DMX_PIN_RE);
  
#ifdef ENABLE_DEBUG
  Serial.println("DMX driver installed, creating mutex...");
#endif
  // Create mutex for thread-safe data access
  dataMutex = xSemaphoreCreateMutex();
  
  // Give DMX driver time to initialize
  delay(100);
  
#ifdef ENABLE_DEBUG
  Serial.println("Creating DMX task...");
#endif
  // Create dedicated DMX task on Core 0 for continuous monitoring
  BaseType_t result = xTaskCreatePinnedToCore(
    dmxTaskWrapper,        // Task function
    "DMX_Task",           // Task name
    4096,                 // Stack size
    this,                 // Parameter (this instance)
    2,                    // Lower priority to avoid conflicts
    &dmxTaskHandle,       // Task handle
    0                     // Pin to Core 0
  );
  
#ifdef ENABLE_DEBUG
  if (result == pdPASS) {
    Serial.println("DMX task created successfully");
  } else {
    Serial.println("Failed to create DMX task!");
  }
#endif
}

void DMXController::dmxTaskWrapper(void *parameter) {
  DMXController *controller = static_cast<DMXController *>(parameter);
  controller->dmxTask();
}

void DMXController::dmxTask() {
  dmx_packet_t packet;
  
#ifdef ENABLE_DEBUG
  Serial.println("DMX task started, waiting for frames...");
#endif
  
  while (true) {
    // Use a very short timeout for rapid polling in dedicated task  
    size_t bytes_received = dmx_receive(DMX_NUM, &packet, pdMS_TO_TICKS(1));
    if (bytes_received > 0) {
      unsigned long now = millis();
      
#ifdef ENABLE_DEBUG
      Serial.print("DMX frame received! Bytes: ");
      Serial.print(bytes_received);
      Serial.print(", Error: ");
      Serial.print(packet.err);
      Serial.print(", Size: ");
      Serial.println(packet.size);
#endif
      
      // Take mutex to update shared data safely
      if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        switch (packet.err) {
        case DMX_OK: {
          dmx_read(DMX_NUM, data, packet.size);
          dmxIsConnected = true;
          lastUpdate = now;
          numSlots = packet.size;
#ifdef ENABLE_DEBUG
          Serial.print("DMX data updated at ");
          Serial.println(now);
#endif
          break;
        }
        case DMX_ERR_TIMEOUT:
          dmxIsConnected = false;
#ifdef ENABLE_DEBUG
          Serial.println("DMX timeout error");
#endif
          break;
          
        case DMX_ERR_IMPROPER_SLOT:
#ifdef ENABLE_DEBUG
          Serial.println("DMX improper slot error");
#endif
          break;
          
        case DMX_ERR_UART_OVERFLOW:
#ifdef ENABLE_DEBUG
          Serial.println("DMX UART overflow error");
#endif
          break;
          
        case DMX_ERR_NOT_ENOUGH_SLOTS:
          numSlots = packet.size;
#ifdef ENABLE_DEBUG
          Serial.print("DMX not enough slots, got ");
          Serial.println(packet.size);
#endif
          break;
        }
        
        xSemaphoreGive(dataMutex);
      } else {
#ifdef ENABLE_DEBUG
        Serial.println("Failed to take mutex in DMX task");
#endif
      }
    } else {
      // No frame available, give other tasks a chance to run
      vTaskDelay(pdMS_TO_TICKS(1));
    }
  }
}

bool DMXController::isConnected() { 
  bool connected = false;
  if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    // Check for connection timeout
    if (dmxIsConnected && (millis() - lastUpdate > 5000)) {
      dmxIsConnected = false;
    }
    connected = dmxIsConnected;
    xSemaphoreGive(dataMutex);
  }
  return connected;
}

void DMXController::loop() {
  // Main loop no longer handles DMX reception - that's done in the dedicated task
  // This can be used for other DMX-related processing if needed
}

const byte *DMXController::getData() const { 
  // Note: In a real implementation, you might want to copy data with mutex protection
  // For now, returning direct pointer (caller should be aware of threading)
  return data; 
}

int DMXController::getDataSize() const { 
  int size = 0;
  if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    size = numSlots;
    xSemaphoreGive(dataMutex);
  }
  return size;
}

unsigned long DMXController::getLastUpdate() const { 
  unsigned long update = 0;
  if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    update = lastUpdate;
    xSemaphoreGive(dataMutex);
  }
  return update;
}
