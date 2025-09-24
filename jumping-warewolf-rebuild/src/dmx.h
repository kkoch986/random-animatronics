#pragma once

#include <Arduino.h>
#include <esp_dmx.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

class DMXController {
public:
  DMXController();
  ~DMXController() = default;

  void begin();
  void loop();

  bool isConnected();

  const byte *getData() const;
  int getDataSize() const;
  unsigned long getLastUpdate() const;
  void setDMXOffset(uint8_t offset) { dmxOffset = offset; }
  uint8_t getDMXOffset() const { return dmxOffset; }

private:
  static const dmx_port_t DMX_NUM = DMX_NUM_0;
  static const int PERSONALITY_COUNT = 0;

  uint8_t dmxOffset = 0;
  bool dmxIsConnected;
  unsigned long lastUpdate;
  dmx_config_t config;
  dmx_personality_t personalities[1];
  byte data[DMX_PACKET_SIZE];
  int numSlots;
  
  // Task and synchronization for continuous DMX monitoring
  TaskHandle_t dmxTaskHandle;
  SemaphoreHandle_t dataMutex;
  
  static void dmxTaskWrapper(void *parameter);
  void dmxTask();
};
