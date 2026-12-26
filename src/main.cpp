#include <Arduino.h>
#include <SPI.h>
#include "web_portal.h"
#include <TFT_eSPI.h>
#include "config.h"
#include "weather_data.h"
#include "wifi_manager.h"
#include "time_manager.h"
#include "weather_api.h"
#include "news_api.h"
#include "market_api.h"
#include "weather_ui.h"
#include "settings_manager.h"

TFT_eSPI tft = TFT_eSPI();
WeatherData weatherData;

WeatherScreen currentScreen = SCREEN_CURRENT;
unsigned long lastScreenRotate = 0;
unsigned long lastClockUpdate = 0;
unsigned long lastWeatherUpdate = 0;
unsigned long lastNewsUpdate = 0;
unsigned long lastMarketUpdate = 0;
bool isTouchPressed = false;
unsigned long lastTouchTime = 0;

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n==========================================");
    Serial.println("  SensorsView Live Dashboard (24x7)       ");
    Serial.println("==========================================");

    // Enable Hardware + Software Watchdog for 24x7 rock-solid operation
    ESP.wdtEnable(8000);

    // Initialize Settings from EEPROM
    settingsMgr.begin();

    // Initialize TFT Display
    tft.init();
    tft.setRotation(3); // 480x320 Landscape (Rotated 180 degrees)
    weatherUi.begin(tft);

    // Step 1: Connecting to Wi-Fi
    weatherUi.drawStartupScreen("Connecting to Wi-Fi...", 20);
    wifiMgr.begin(WIFI_SSID, WIFI_PASSWORD);

    int wifiTimeout = 0;
    while (!wifiMgr.isConnected() && wifiTimeout < 40) {
        ESP.wdtFeed();
        delay(500);
        wifiTimeout++;
        int progress = 20 + min(25, wifiTimeout);
        weatherUi.drawStartupScreen("Connecting to Wi-Fi...", progress);
        Serial.print(".");
    }
    Serial.println();

    if (wifiMgr.isConnected()) {
        Serial.printf("[WiFi] Connected! IP: %s\n", wifiMgr.getIP().c_str());
    } else {
        Serial.println("[WiFi] Connection timed out. Will retry in background.");
    }

    // Step 2: Synchronize NTP Time
    weatherUi.drawStartupScreen("Synchronizing NTP Time...", 55);
    timeMgr.begin(TIMEZONE_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER_1, NTP_SERVER_2);

    int ntpTimeout = 0;
    while (!timeMgr.isSynchronized() && ntpTimeout < 15) {
        ESP.wdtFeed();
        delay(300);
        ntpTimeout++;
    }

    // Step 3: Fetch Weather Data
    weatherUi.drawStartupScreen("Downloading Weather Data...", 75);
    weatherApi.begin();
    weatherApi.updateWeatherData(weatherData);

    // Step 4: Initialize News & Market Data
    weatherUi.drawStartupScreen("Initializing News & Markets...", 90);
    newsApi.begin(newsData);
    marketApi.begin(marketData);

    if (wifiMgr.isConnected()) {
        newsApi.updateNewsData(newsData);
        marketApi.updateMarketData(marketData);
    }

    // Step 5: Start Web Configuration Portal
    webPortal.begin();

    weatherUi.drawStartupScreen("SensorsView Ready!", 100);
    delay(500);

    // Initial Screen Render on first enabled screen
    currentScreen = (WeatherScreen)settingsMgr.getNextEnabledScreen(SCREEN_COUNT - 1);
    lastScreenRotate = millis();
    lastWeatherUpdate = millis();
    lastNewsUpdate = millis();
    lastMarketUpdate = millis();
    weatherUi.showScreen(currentScreen, weatherData);
}

void checkTouch() {
    uint16_t touchX = 0, touchY = 0;
    bool touched = tft.getTouch(&touchX, &touchY);

    if (touched && !isTouchPressed && (millis() - lastTouchTime > 500)) {
        isTouchPressed = true;
        lastTouchTime = millis();
        Serial.printf("[Touch] Tapped at (%d, %d). Advancing screen.\n", touchX, touchY);

        // Advance to next user-enabled screen
        currentScreen = (WeatherScreen)settingsMgr.getNextEnabledScreen(currentScreen);
        weatherUi.showScreen(currentScreen, weatherData);
        lastScreenRotate = millis(); // Reset rotation timer on user touch
    } else if (!touched) {
        isTouchPressed = false;
    }
}

void loop() {
    // Feed watchdog on every iteration
    ESP.wdtFeed();

    wifiMgr.update();
    webPortal.update();

    unsigned long currentMillis = millis();
    webPortal.setCurrentScreen(currentScreen);

    // Process Remote Control Actions from Web Portal
    WebControlFlags& flags = webPortal.getFlags();
    if (flags.nextScreen) {
        currentScreen = (WeatherScreen)settingsMgr.getNextEnabledScreen(currentScreen);
        weatherUi.showScreen(currentScreen, weatherData);
        lastScreenRotate = currentMillis;
    }
    if (flags.prevScreen) {
        currentScreen = (WeatherScreen)settingsMgr.getPrevEnabledScreen(currentScreen);
        weatherUi.showScreen(currentScreen, weatherData);
        lastScreenRotate = currentMillis;
    }
    if (flags.gotoScreen >= 0 && flags.gotoScreen < SCREEN_COUNT) {
        currentScreen = (WeatherScreen)flags.gotoScreen;
        weatherUi.showScreen(currentScreen, weatherData);
        lastScreenRotate = currentMillis;
    }
    if (flags.refreshWeather) {
        Serial.println("[WebPortal] Force Refresh Weather requested.");
        if (wifiMgr.isConnected()) {
            weatherApi.updateWeatherData(weatherData);
            weatherUi.showScreen(currentScreen, weatherData);
        }
        lastWeatherUpdate = currentMillis;
    }
    if (flags.refreshNews) {
        Serial.println("[WebPortal] Force Refresh News requested.");
        if (wifiMgr.isConnected()) {
            newsApi.updateNewsData(newsData);
            if (currentScreen == SCREEN_NEWS_1 || currentScreen == SCREEN_NEWS_2) {
                weatherUi.showScreen(currentScreen, weatherData);
            }
        }
        lastNewsUpdate = currentMillis;
    }
    if (flags.refreshMarket) {
        Serial.println("[WebPortal] Force Refresh Market requested.");
        if (wifiMgr.isConnected()) {
            marketApi.updateMarketData(marketData);
            if (currentScreen == SCREEN_MARKET || currentScreen == SCREEN_COMMODITIES) {
                weatherUi.showScreen(currentScreen, weatherData);
            }
        }
        lastMarketUpdate = currentMillis;
    }
    webPortal.clearFlags();

    // 1. Clock & Date Update Every Second (Flicker-Free, top bar only)
    if (currentMillis - lastClockUpdate >= CLOCK_UPDATE_INTERVAL) {
        lastClockUpdate = currentMillis;
        weatherUi.updateClockOnly(weatherData);
    }

    // 2. Screen Rotation (Respects user autoScroll toggle & dwell time)
    if (settingsMgr.getSettings().autoScrollEnabled) {
        unsigned long rotInterval = settingsMgr.getScrollDurationMs();
        if (currentMillis - lastScreenRotate >= rotInterval) {
            lastScreenRotate = currentMillis;
            currentScreen = (WeatherScreen)settingsMgr.getNextEnabledScreen(currentScreen);
            Serial.printf("[UI] Rotating to screen %d/%d\n", (int)currentScreen + 1, SCREEN_COUNT);
            weatherUi.showScreen(currentScreen, weatherData);
        }
    }

    // 3. Background Weather Data Update (User-configured interval, or 30s retry on error)
    unsigned long weatherInterval = weatherData.valid ? settingsMgr.getWeatherIntervalMs() : API_RETRY_INTERVAL;
    if (currentMillis - lastWeatherUpdate >= weatherInterval) {
        lastWeatherUpdate = currentMillis;
        Serial.println("[Loop] Performing background weather update...");
        if (wifiMgr.isConnected()) {
            bool success = weatherApi.updateWeatherData(weatherData);
            if (success && currentScreen <= SCREEN_LIVING_INDEX) {
                weatherUi.showScreen(currentScreen, weatherData);
            }
        }
    }

    // 4. Background News Update (User-configured interval)
    unsigned long newsInterval = settingsMgr.getNewsIntervalMs();
    if (currentMillis - lastNewsUpdate >= newsInterval) {
        lastNewsUpdate = currentMillis;
        Serial.println("[Loop] Performing background news update...");
        if (wifiMgr.isConnected()) {
            bool success = newsApi.updateNewsData(newsData);
            if (success && (currentScreen == SCREEN_NEWS_1 || currentScreen == SCREEN_NEWS_2)) {
                weatherUi.showScreen(currentScreen, weatherData);
            }
        }
    }

    // 5. Background Market Update (User-configured interval)
    unsigned long marketInterval = settingsMgr.getMarketIntervalMs();
    if (currentMillis - lastMarketUpdate >= marketInterval) {
        lastMarketUpdate = currentMillis;
        Serial.println("[Loop] Performing background market update...");
        if (wifiMgr.isConnected()) {
            bool success = marketApi.updateMarketData(marketData);
            if (success && (currentScreen == SCREEN_MARKET || currentScreen == SCREEN_COMMODITIES)) {
                weatherUi.showScreen(currentScreen, weatherData);
            }
        }
    }

    // 6. Touch Navigation Check
    checkTouch();

    delay(30);
    yield();
}
