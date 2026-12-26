#pragma once
#include <Arduino.h>
#include <FS.h>
using fs::FS;
using fs::File;
using fs::Dir;
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "settings_manager.h"
#include "weather_data.h"

struct WebControlFlags {
    bool nextScreen = false;
    bool prevScreen = false;
    int  gotoScreen = -1;
    bool refreshWeather = false;
    bool refreshNews = false;
    bool refreshMarket = false;
    bool reboot = false;
};

class WebPortal {
public:
    void begin();
    void update();

    WebControlFlags& getFlags() { return _flags; }
    void clearFlags();

    void setCurrentScreen(WeatherScreen screen) { _currentScreen = screen; }

private:
    ESP8266WebServer _server{80};
    WebControlFlags _flags;
    WeatherScreen _currentScreen = SCREEN_CURRENT;
    unsigned long _rebootScheduledTime = 0;

    void setupRoutes();
    void handleRoot();
    void handleApiStatus();
    void handleApiGetSettings();
    void handleApiPostSettings();
    void handleApiControl();
    void handleNotFound();

    static const char* getScreenName(int idx);
};

extern WebPortal webPortal;
