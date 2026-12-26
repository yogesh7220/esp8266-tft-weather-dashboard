#include "settings_manager.h"
#include <EEPROM.h>

SettingsManager settingsMgr;

void SettingsManager::loadDefaults() {
    _settings.magic = SETTINGS_MAGIC;
    _settings.version = 1;
    // Enable all 20 screens by default: (1 << 20) - 1
    _settings.enabledScreensMask = (1UL << SCREEN_COUNT) - 1UL;
    _settings.scrollDurationSec = 8;
    _settings.autoScrollEnabled = true;
    _settings.weatherIntervalMin = 10;
    _settings.newsIntervalMin = 15;
    _settings.marketIntervalMin = 15;

    strncpy(_settings.locationName, LOCATION_NAME, sizeof(_settings.locationName) - 1);
    _settings.locationName[sizeof(_settings.locationName) - 1] = '\0';

    strncpy(_settings.locationLat, LOCATION_LAT, sizeof(_settings.locationLat) - 1);
    _settings.locationLat[sizeof(_settings.locationLat) - 1] = '\0';

    strncpy(_settings.locationLon, LOCATION_LON, sizeof(_settings.locationLon) - 1);
    _settings.locationLon[sizeof(_settings.locationLon) - 1] = '\0';
}

void SettingsManager::begin() {
    EEPROM.begin(256);
    EEPROM.get(0, _settings);

    if (_settings.magic != SETTINGS_MAGIC) {
        Serial.println("[Settings] No valid EEPROM settings found. Loading defaults.");
        loadDefaults();
        save();
    } else {
        Serial.println("[Settings] Successfully loaded settings from EEPROM.");
        // Safety bounds check
        if (_settings.scrollDurationSec < 3 || _settings.scrollDurationSec > 300) {
            _settings.scrollDurationSec = 8;
        }
        if (_settings.weatherIntervalMin < 3 || _settings.weatherIntervalMin > 180) {
            _settings.weatherIntervalMin = 10;
        }
        if (_settings.newsIntervalMin < 3 || _settings.newsIntervalMin > 180) {
            _settings.newsIntervalMin = 15;
        }
        if (_settings.marketIntervalMin < 3 || _settings.marketIntervalMin > 180) {
            _settings.marketIntervalMin = 15;
        }
        if ((_settings.enabledScreensMask & ((1UL << SCREEN_COUNT) - 1UL)) == 0) {
            // If all screens were unchecked, enable current screen as fallback
            _settings.enabledScreensMask = 1UL;
        }
    }
}

bool SettingsManager::save() {
    EEPROM.put(0, _settings);
    bool success = EEPROM.commit();
    Serial.printf("[Settings] Saved settings to EEPROM (%s)\n", success ? "OK" : "FAILED");
    return success;
}

bool SettingsManager::isScreenEnabled(int screenIdx) const {
    if (screenIdx < 0 || screenIdx >= SCREEN_COUNT) return false;
    return (_settings.enabledScreensMask & (1UL << screenIdx)) != 0;
}

void SettingsManager::setScreenEnabled(int screenIdx, bool enabled) {
    if (screenIdx < 0 || screenIdx >= SCREEN_COUNT) return;
    if (enabled) {
        _settings.enabledScreensMask |= (1UL << screenIdx);
    } else {
        _settings.enabledScreensMask &= ~(1UL << screenIdx);
    }
}

void SettingsManager::setAllScreens(bool enabled) {
    if (enabled) {
        _settings.enabledScreensMask = (1UL << SCREEN_COUNT) - 1UL;
    } else {
        _settings.enabledScreensMask = 1UL; // Always keep screen 1 enabled as minimum
    }
}

int SettingsManager::getNextEnabledScreen(int currentScreen) const {
    // If mask is 0, fallback to SCREEN_CURRENT
    if ((_settings.enabledScreensMask & ((1UL << SCREEN_COUNT) - 1UL)) == 0) {
        return SCREEN_CURRENT;
    }

    int next = currentScreen;
    for (int i = 0; i < SCREEN_COUNT; i++) {
        next = (next + 1) % SCREEN_COUNT;
        if (isScreenEnabled(next)) {
            return next;
        }
    }
    return SCREEN_CURRENT;
}

int SettingsManager::getPrevEnabledScreen(int currentScreen) const {
    if ((_settings.enabledScreensMask & ((1UL << SCREEN_COUNT) - 1UL)) == 0) {
        return SCREEN_CURRENT;
    }

    int prev = currentScreen;
    for (int i = 0; i < SCREEN_COUNT; i++) {
        prev = (prev - 1 + SCREEN_COUNT) % SCREEN_COUNT;
        if (isScreenEnabled(prev)) {
            return prev;
        }
    }
    return SCREEN_CURRENT;
}
