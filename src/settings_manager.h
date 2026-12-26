#pragma once
#include <Arduino.h>
#include "weather_data.h"
#include "config.h"

#define SETTINGS_MAGIC 0x53565432 // "SVT2"

struct AppSettings {
    uint32_t magic;
    uint16_t version;
    uint32_t enabledScreensMask;    // Bitmask for screens 0 to SCREEN_COUNT-1
    uint16_t scrollDurationSec;     // Dwell time per screen in seconds (3-120)
    bool     autoScrollEnabled;     // Auto-scrolling toggle
    uint16_t weatherIntervalMin;    // Weather fetch interval in minutes
    uint16_t newsIntervalMin;       // News fetch interval in minutes
    uint16_t marketIntervalMin;     // Market fetch interval in minutes
    char     locationName[24];      // City name e.g. "GWALIOR"
    char     locationLat[16];       // Latitude e.g. "26.2183"
    char     locationLon[16];       // Longitude e.g. "78.1828"
};

class SettingsManager {
public:
    void begin();
    void loadDefaults();
    bool save();

    bool isScreenEnabled(int screenIdx) const;
    void setScreenEnabled(int screenIdx, bool enabled);
    void setAllScreens(bool enabled);

    int getNextEnabledScreen(int currentScreen) const;
    int getPrevEnabledScreen(int currentScreen) const;

    AppSettings& getSettings() { return _settings; }
    const AppSettings& getSettings() const { return _settings; }

    uint32_t getScrollDurationMs() const { 
        return (uint32_t)(_settings.scrollDurationSec > 0 ? _settings.scrollDurationSec : 8) * 1000UL; 
    }
    uint32_t getWeatherIntervalMs() const { 
        return (uint32_t)(_settings.weatherIntervalMin > 0 ? _settings.weatherIntervalMin : 10) * 60000UL; 
    }
    uint32_t getNewsIntervalMs() const { 
        return (uint32_t)(_settings.newsIntervalMin > 0 ? _settings.newsIntervalMin : 15) * 60000UL; 
    }
    uint32_t getMarketIntervalMs() const { 
        return (uint32_t)(_settings.marketIntervalMin > 0 ? _settings.marketIntervalMin : 15) * 60000UL; 
    }

private:
    AppSettings _settings;
};

extern SettingsManager settingsMgr;
