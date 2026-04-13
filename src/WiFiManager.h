#pragma once

#include <Arduino.h>

class WiFiManager {
public:
    WiFiManager();

    // Connect to WiFi. Returns true when connected.
    bool connect(const char* ssid, const char* password, uint32_t timeoutMs = 15000);

    bool isConnected();
};
