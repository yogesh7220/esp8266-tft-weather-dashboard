#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "weather_data.h"
#include "config.h"

#define DEG_SYM "\xF8"

class WeatherUI {
public:
    void begin(TFT_eSPI& tft);
    void drawStartupScreen(const char* stepMessage, int progressPercent);
    void showScreen(WeatherScreen screen, const WeatherData& data);
    void updateClockOnly(const WeatherData& data);
    void showOfflineBadge(bool isOffline);

private:
    TFT_eSPI* _tft;
    char _lastClockStr[36];

    void drawTopBar(const WeatherData& data);
    void drawBottomIndicator(WeatherScreen currentScreen);

    void drawCurrentWeather(const WeatherData& data);
    void drawHourlyForecast(const WeatherData& data);
    void drawDailyForecast(const WeatherData& data);
    void drawAirQuality(const WeatherData& data);
    void drawWeatherDetails(const WeatherData& data);
    void drawSunEnvironment(const WeatherData& data);
    void drawSystemStatus(const WeatherData& data);

    // Advanced Visual & Innovative Screens
    void drawHourlyForecastLate(const WeatherData& data);
    void drawWeatherChart(const WeatherData& data);
    void drawWindRadar(const WeatherData& data);
    void drawPrecipMoisture(const WeatherData& data);
    void drawUvSolar(const WeatherData& data);
    void drawMoonAstronomy(const WeatherData& data);
    void drawRegionalMetros(const WeatherData& data);
    void drawLivingIndex(const WeatherData& data);

    // India Top Headlines News Screens (3 news per page)
    void drawNewsScreen(int pageIndex);

    // Financial Markets, Commodities & Global World Time
    void drawMarketScreen();
    void drawCommoditiesScreen();
    void drawWorldClocksScreen();

    void drawWrappedText(const char* text, int centerX, int startY, int maxW, int lineH, int maxLines, uint16_t color, uint16_t bg, uint8_t textSize);
    const char* getWindDirectionStr(int degrees);
};

extern WeatherUI weatherUi;
