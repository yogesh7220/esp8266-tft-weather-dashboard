#include "wifi_manager.h"

WiFiManager wifiMgr;

void WiFiManager::begin(const char* ssid, const char* password) {
    _ssid = ssid;
    _password = password;

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    Serial.printf("[WiFi] Connecting to %s...\n", _ssid);
    WiFi.begin(_ssid, _password);
}

void WiFiManager::update() {
    if (WiFi.status() != WL_CONNECTED) {
        unsigned long currentMillis = millis();
        if (currentMillis - _lastReconnectAttempt > 15000) {
            _lastReconnectAttempt = currentMillis;
            Serial.println("[WiFi] Reconnecting...");
            WiFi.reconnect();
        }
    }
}

bool WiFiManager::isConnected() {
    return (WiFi.status() == WL_CONNECTED);
}

int WiFiManager::getRSSI() {
    if (!isConnected()) return -100;
    return WiFi.RSSI();
}

int WiFiManager::getSignalQuality() {
    if (!isConnected()) return 0;
    int rssi = WiFi.RSSI();
    if (rssi >= -60) return 4;
    if (rssi >= -70) return 3;
    if (rssi >= -80) return 2;
    if (rssi >= -90) return 1;
    return 0;
}

String WiFiManager::getIP() {
    if (!isConnected()) return "0.0.0.0";
    return WiFi.localIP().toString();
}

const char* WiFiManager::getSSID() {
    return _ssid;
}
