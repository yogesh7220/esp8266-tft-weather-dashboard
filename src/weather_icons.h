#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

class WeatherIcons {
public:
    // Weather condition icon (WMO code)
    // isNight flag allows rendering moon instead of sun at night
    static void drawWeatherIcon(TFT_eSPI& tft, int x, int y, int wmoCode, bool isNight, int size = 1);

    // Weather condition helpers
    static const char* getWeatherCondition(int wmoCode);
    static const char* getWeatherDescription(int wmoCode);

    // Utility icons
    static void drawWiFiIcon(TFT_eSPI& tft, int x, int y, int signalBars); // 0 to 4 bars
    static void drawDropIcon(TFT_eSPI& tft, int x, int y, uint16_t color = TFT_CYAN);
    static void drawWindIcon(TFT_eSPI& tft, int x, int y, uint16_t color = TFT_LIGHTGREY);
    static void drawThermometerIcon(TFT_eSPI& tft, int x, int y, uint16_t color = TFT_RED);
    static void drawSunriseIcon(TFT_eSPI& tft, int x, int y);
    static void drawSunsetIcon(TFT_eSPI& tft, int x, int y);
    static void drawAqiBadge(TFT_eSPI& tft, int x, int y, int w, int h, int aqi, const char* category);

private:
    static void drawSun(TFT_eSPI& tft, int cx, int cy, int r);
    static void drawMoon(TFT_eSPI& tft, int cx, int cy, int r);
    static void drawCloud(TFT_eSPI& tft, int cx, int cy, int scale, uint16_t color = TFT_WHITE);
    static void drawRain(TFT_eSPI& tft, int cx, int cy, int scale, bool heavy = false);
    static void drawLightning(TFT_eSPI& tft, int cx, int cy, int scale);
    static void drawSnow(TFT_eSPI& tft, int cx, int cy, int scale);
    static void drawFog(TFT_eSPI& tft, int cx, int cy, int scale);
};
