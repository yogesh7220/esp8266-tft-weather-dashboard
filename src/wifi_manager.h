#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>

class WiFiManager {
public:
    void begin(const char* ssid, const char* password);
    void update();
    bool isConnected();
    int getRSSI();
    int getSignalQuality(); // 0 to 4 bars
    String getIP();
    const char* getSSID();

private:
    const char* _ssid;
    const char* _password;
    unsigned long _lastReconnectAttempt = 0;
};

extern WiFiManager wifiMgr;
