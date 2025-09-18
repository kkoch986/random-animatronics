#pragma once

#include <Arduino.h>
#include <WiFi.h>

class WiFiManager {
public:
    WiFiManager();
    ~WiFiManager() = default;

    bool begin(const char* ssid, const char* password);
    bool isConnected();
    String getLocalIP();
    
private:
    const char* wl_status_to_string(wl_status_t status);
};