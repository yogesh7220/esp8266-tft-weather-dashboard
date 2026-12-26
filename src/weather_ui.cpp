#include "weather_ui.h"
#include "weather_icons.h"
#include "time_manager.h"
#include "wifi_manager.h"
#include "theme.h"
#include "news_data.h"
#include "market_data.h"

WeatherUI weatherUi;

void WeatherUI::begin(TFT_eSPI& tft) {
    _tft = &tft;
    _tft->setAttribute(CP437_SWITCH, true);
    _tft->setAttribute(UTF8_SWITCH, false);
    _lastClockStr[0] = '\0';
}

void WeatherUI::drawStartupScreen(const char* stepMessage, int progressPercent) {
    _tft->fillScreen(COLOR_BG);

    // Title Box
    _tft->fillRoundRect(30, 45, 420, 80, 8, COLOR_CARD);
    _tft->drawRoundRect(30, 45, 420, 80, 8, COLOR_BORDER);

    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("SENSORSVIEW", 240, 72);

    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString("Live Weather Dashboard", 240, 102);

    // Progress Status Box
    _tft->fillRoundRect(30, 145, 420, 115, 8, COLOR_CARD);
    _tft->drawRoundRect(30, 145, 420, 115, 8, COLOR_BORDER);

    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(stepMessage, 240, 180);

    // Progress Bar
    int barW = 360;
    int barH = 14;
    int barX = 60;
    int barY = 220;
    _tft->drawRoundRect(barX, barY, barW, barH, 4, COLOR_BORDER);
    int fillW = (barW - 4) * progressPercent / 100;
    if (fillW > 0) {
        _tft->fillRoundRect(barX + 2, barY + 2, fillW, barH - 4, 3, COLOR_GREEN);
    }
}

const char* WeatherUI::getWindDirectionStr(int deg) {
    if (deg >= 338 || deg < 23) return "N";
    if (deg < 68) return "NE";
    if (deg < 113) return "E";
    if (deg < 158) return "SE";
    if (deg < 203) return "S";
    if (deg < 248) return "SW";
    if (deg < 293) return "W";
    return "NW";
}

void WeatherUI::drawTopBar(const WeatherData& data) {
    // Top Bar Background
    _tft->fillRect(0, 0, SCREEN_WIDTH, 34, COLOR_CARD);
    _tft->drawFastHLine(0, 34, SCREEN_WIDTH, COLOR_BORDER);

    // Company Brand (Left: X=12 to ~144)
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(ML_DATUM);
    _tft->drawString("SensorsView", 12, 17);

    // Live Local Time (Center: X=240, spans ~192 to 288)
    char timeStr[16];
    timeMgr.getTimeString12H(timeStr, sizeof(timeStr));

    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString(timeStr, 240, 17);

    // Date (Right: DD/MM/YYYY, MR_DATUM at X=440, spans ~320 to 440)
    char dateStr[16];
    timeMgr.getDateDDMMYYYY(dateStr, sizeof(dateStr));
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MR_DATUM);
    _tft->drawString(dateStr, 440, 17);

    // Save state for updateClockOnly
    snprintf(_lastClockStr, sizeof(_lastClockStr), "%s  %s", timeStr, dateStr);

    // WiFi Indicator (Far Right: X=452)
    int signalBars = wifiMgr.getSignalQuality();
    WeatherIcons::drawWiFiIcon(*_tft, 452, 9, signalBars);

    if (data.apiError) {
        _tft->setTextColor(COLOR_RED, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(MR_DATUM);
        _tft->drawString("!", 448, 17);
    }
}

void WeatherUI::drawBottomIndicator(WeatherScreen currentScreen) {
    // 20 screens indicator dots centered at X=240, Y=312
    int totalScreens = SCREEN_COUNT;
    int spacing = 12;
    int startX = 240 - ((totalScreens - 1) * spacing) / 2;
    int dotY = 312;

    for (int i = 0; i < totalScreens; i++) {
        uint16_t col = COLOR_BORDER;
        int r = 2;
        if (i == (int)currentScreen) {
            r = 4;
            if (i <= (int)SCREEN_DAILY) col = COLOR_ACCENT;
            else if (i <= (int)SCREEN_SUN) col = COLOR_ORANGE;
            else if (i <= (int)SCREEN_LIVING_INDEX) col = COLOR_CYAN;
            else if (i <= (int)SCREEN_NEWS_2) col = COLOR_GREEN;
            else if (i <= (int)SCREEN_WORLD_CLOCKS) col = COLOR_ORANGE;
            else col = COLOR_ACCENT;
        }
        _tft->fillCircle(startX + i * spacing, dotY, r, col);
    }

    // Left Category Badge
    _tft->setTextSize(1);
    _tft->setTextDatum(ML_DATUM);
    _tft->setTextColor(COLOR_MUTED, COLOR_BG);
    if (currentScreen <= SCREEN_DAILY) {
        _tft->drawString("FORECAST", 14, dotY);
    } else if (currentScreen <= SCREEN_SUN) {
        _tft->drawString("ATMOSPHERE", 14, dotY);
    } else if (currentScreen <= SCREEN_LIVING_INDEX) {
        _tft->drawString("ASTRONOMY", 14, dotY);
    } else if (currentScreen <= SCREEN_NEWS_2) {
        _tft->drawString("INDIA NEWS", 14, dotY);
    } else if (currentScreen <= SCREEN_WORLD_CLOCKS) {
        _tft->drawString("FINANCE", 14, dotY);
    } else {
        _tft->drawString("SYSTEM", 14, dotY);
    }

    // Right Page Number Badge
    char pageBuf[32];
    snprintf(pageBuf, sizeof(pageBuf), "PG %d/%d", ((int)currentScreen + 1), totalScreens);
    _tft->setTextDatum(MR_DATUM);
    _tft->drawString(pageBuf, 466, dotY);
}

void WeatherUI::updateClockOnly(const WeatherData& data) {
    char timeStr[16];
    char dateStr[16];
    char currentClock[36];
    timeMgr.getTimeString12H(timeStr, sizeof(timeStr));
    timeMgr.getDateDDMMYYYY(dateStr, sizeof(dateStr));
    snprintf(currentClock, sizeof(currentClock), "%s  %s", timeStr, dateStr);

    // If clock and date have not changed, do nothing
    if (strcmp(currentClock, _lastClockStr) == 0) {
        return;
    }
    strncpy(_lastClockStr, currentClock, sizeof(_lastClockStr) - 1);

    // Redraw time in-place (ZERO FLICKER)
    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString(timeStr, 240, 17);

    // Redraw date in-place
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MR_DATUM);
    _tft->drawString(dateStr, 440, 17);

    // Update WiFi indicator in-place
    int signalBars = wifiMgr.getSignalQuality();
    WeatherIcons::drawWiFiIcon(*_tft, 452, 9, signalBars);
}

// =======================================================
// SCREEN 1: CURRENT WEATHER
// =======================================================
void WeatherUI::drawCurrentWeather(const WeatherData& data) {
    int currentHour = timeMgr.getHour24();
    bool isNight = (currentHour < 6 || currentHour >= 19);

    // Weather Icon (Left, centered at X=120, Y=105)
    WeatherIcons::drawWeatherIcon(*_tft, 120, 105, data.weatherCode, isNight, 3);

    // Weather Condition & Description (Centered at X=120)
    _tft->setTextColor(COLOR_ACCENT, COLOR_BG);
    if (strlen(data.condition) > 14) {
        _tft->setTextSize(1);
    } else {
        _tft->setTextSize(2);
    }
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString(data.condition, 120, 160);

    char feelsStr[32];
    snprintf(feelsStr, sizeof(feelsStr), "Feels like %.0f" DEG_SYM "C", data.feelsLike);
    _tft->setTextColor(COLOR_MUTED, COLOR_BG);
    _tft->setTextSize(2);
    _tft->drawString(feelsStr, 120, 185);

    // HUGE Temperature on Right (Centered area X=345)
    char tempNum[8];
    snprintf(tempNum, sizeof(tempNum), "%.0f", data.temperature);
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(6);
    _tft->setTextDatum(MR_DATUM);
    _tft->drawString(tempNum, 345, 105);

    // Smooth hollow circle for degree
    _tft->drawCircle(362, 75, 5, COLOR_TEXT);
    _tft->drawCircle(362, 75, 4, COLOR_TEXT);

    // 'C' unit
    _tft->setTextSize(3);
    _tft->setTextDatum(TL_DATUM);
    _tft->drawString("C", 374, 75);

    // High / Low (Centered at X=345)
    char hlStr[32];
    snprintf(hlStr, sizeof(hlStr), "H: %.0f" DEG_SYM "   L: %.0f" DEG_SYM, data.tempMax, data.tempMin);
    _tft->setTextColor(COLOR_ORANGE, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString(hlStr, 345, 160);

    // Location (Centered at X=345)
    _tft->setTextColor(COLOR_GREEN, COLOR_BG);
    _tft->setTextSize(2);
    _tft->drawString(data.location, 345, 185);

    // Bottom Information Card (Centered Metrics in each column)
    int cardY = 212;
    int cardH = 88;
    _tft->fillRoundRect(12, cardY, 456, cardH, 8, COLOR_CARD);
    _tft->drawRoundRect(12, cardY, 456, cardH, 8, COLOR_BORDER);

    int colW = 114;
    _tft->setTextDatum(TC_DATUM);

    // 1. Humidity (Centered at col1 center)
    int c1X = 12 + colW / 2;
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("HUMIDITY", c1X, cardY + 14);

    char humStr[16];
    snprintf(humStr, sizeof(humStr), "%.0f%%", data.humidity);
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(humStr, c1X, cardY + 36);

    // 2. Wind (Centered at col2 center)
    int c2X = 12 + colW + colW / 2;
    _tft->drawFastVLine(12 + colW, cardY + 10, cardH - 20, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("WIND SPEED", c2X, cardY + 14);

    char windStr[24];
    snprintf(windStr, sizeof(windStr), "%.0f km/h", data.windSpeed);
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(windStr, c2X, cardY + 36);

    // 3. Rain Probability (Centered at col3 center)
    int c3X = 12 + colW * 2 + colW / 2;
    _tft->drawFastVLine(12 + colW * 2, cardY + 10, cardH - 20, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("RAIN PROB", c3X, cardY + 14);

    char rainStr[16];
    snprintf(rainStr, sizeof(rainStr), "%d%%", data.rainProbability);
    _tft->setTextColor(COLOR_BLUE, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(rainStr, c3X, cardY + 36);

    // 4. Pressure (Centered at col4 center)
    int c4X = 12 + colW * 3 + colW / 2;
    _tft->drawFastVLine(12 + colW * 3, cardY + 10, cardH - 20, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("PRESSURE", c4X, cardY + 14);

    char presStr[16];
    snprintf(presStr, sizeof(presStr), "%.0f hPa", data.pressure);
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(presStr, c4X, cardY + 36);

    // Last Update String at bottom of card (Centered at 240)
    char updateStr[64];
    snprintf(updateStr, sizeof(updateStr), "SensorsView Weather Dashboard  |  Updated: %s", data.lastUpdateStr);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(BC_DATUM);
    _tft->drawString(updateStr, 240, cardY + cardH - 6);
}

// =======================================================
// SCREEN 2: HOURLY FORECAST
// =======================================================
void WeatherUI::drawHourlyForecast(const WeatherData& data) {
    // Header (Centered at 240)
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("HOURLY FORECAST (NEXT 6 HOURS)", 240, 44);

    int colW = 72;
    int gap = 5;
    int startX = 11;
    int cardY = 72;
    int cardH = 224;

    for (int i = 0; i < 6 && i < HOURLY_HOURS_COUNT; i++) {
        int x = startX + i * (colW + gap);
        int midX = x + colW / 2;
        const HourlyPoint& hp = data.hourly[i];

        // Column Card
        _tft->fillRoundRect(x, cardY, colW, cardH, 6, COLOR_CARD);
        _tft->drawRoundRect(x, cardY, colW, cardH, 6, COLOR_BORDER);

        // Time (Centered)
        _tft->setTextColor((i == 0) ? COLOR_GREEN : COLOR_ACCENT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(hp.timeStr, midX, cardY + 10);

        // Divider
        _tft->drawFastHLine(x + 6, cardY + 34, colW - 12, COLOR_BORDER);

        // Weather Icon (Centered)
        WeatherIcons::drawWeatherIcon(*_tft, midX, cardY + 68, hp.weatherCode, false, 1);

        // Temperature (Centered)
        char tBuf[16];
        snprintf(tBuf, sizeof(tBuf), "%.0f" DEG_SYM, hp.temp);
        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->drawString(tBuf, midX, cardY + 112);

        // Divider
        _tft->drawFastHLine(x + 6, cardY + 144, colW - 12, COLOR_BORDER);

        // Rain Probability (Centered)
        WeatherIcons::drawDropIcon(*_tft, midX - 4, cardY + 158, COLOR_BLUE);
        char rBuf[16];
        snprintf(rBuf, sizeof(rBuf), "%d%%", hp.rainProb);
        _tft->setTextColor(COLOR_BLUE, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->drawString(rBuf, midX, cardY + 180);
    }
}

// =======================================================
// SCREEN 3: 5-DAY FORECAST
// =======================================================
void WeatherUI::drawDailyForecast(const WeatherData& data) {
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("5-DAY EXTENDED FORECAST", 240, 44);

    int rowH = 43;
    int gap = 5;
    int startY = 70;

    for (int i = 0; i < DAILY_DAYS_COUNT; i++) {
        int y = startY + i * (rowH + gap);
        int midY = y + rowH / 2;
        const DailyPoint& dp = data.daily[i];

        // Row background
        _tft->fillRoundRect(12, y, 456, rowH, 6, COLOR_CARD);
        _tft->drawRoundRect(12, y, 456, rowH, 6, COLOR_BORDER);

        // Day Name (Centered in col 1: X=48)
        _tft->setTextColor((i == 0) ? COLOR_GREEN : COLOR_ACCENT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(MC_DATUM);
        _tft->drawString(dp.dayName, 48, midY);

        // Icon (Centered at X=105)
        WeatherIcons::drawWeatherIcon(*_tft, 105, midY, dp.weatherCode, false, 1);

        // Condition Text (Centered in col 2: X=190)
        char condBuf[20];
        strncpy(condBuf, WeatherIcons::getWeatherCondition(dp.weatherCode), 15);
        condBuf[15] = '\0';
        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->setTextDatum(MC_DATUM);
        _tft->drawString(condBuf, 190, midY);

        // Temp Range: High / Low (Centered in col 3: X=315)
        char hlBuf[24];
        snprintf(hlBuf, sizeof(hlBuf), "%.0f" DEG_SYM " / %.0f" DEG_SYM, dp.tempMax, dp.tempMin);
        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(MC_DATUM);
        _tft->drawString(hlBuf, 315, midY);

        // Rain Probability (Centered in col 4: X=415)
        WeatherIcons::drawDropIcon(*_tft, 380, midY - 7, COLOR_BLUE);
        char rainBuf[16];
        snprintf(rainBuf, sizeof(rainBuf), "%d%%", dp.rainProb);
        _tft->setTextColor(COLOR_BLUE, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(MC_DATUM);
        _tft->drawString(rainBuf, 418, midY);
    }
}

// =======================================================
// SCREEN 4: AIR QUALITY
// =======================================================
void WeatherUI::drawAirQuality(const WeatherData& data) {
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("AIR QUALITY INDEX (AQI)", 240, 44);

    // Left Card (Main AQI Badge)
    _tft->fillRoundRect(14, 70, 190, 226, 8, COLOR_CARD);
    _tft->drawRoundRect(14, 70, 190, 226, 8, COLOR_BORDER);

    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("CURRENT AQI", 109, 85);

    // MASSIVE AQI Number (Centered at 109)
    char aqiBuf[16];
    snprintf(aqiBuf, sizeof(aqiBuf), "%d", data.aqi);
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(6);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString(aqiBuf, 109, 150);

    // Status Badge (Centered horizontally)
    WeatherIcons::drawAqiBadge(*_tft, 28, 225, 162, 45, data.aqi, data.aqiCategory);

    // Right Card (Pollutants Grid)
    int rightCardMid = 218 + 248 / 2; // = 342
    _tft->fillRoundRect(218, 70, 248, 226, 8, COLOR_CARD);
    _tft->drawRoundRect(218, 70, 248, 226, 8, COLOR_BORDER);

    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("Pollutant Breakdown", rightCardMid, 85);

    _tft->drawFastHLine(232, 110, 220, COLOR_BORDER);

    struct Pollutant { const char* name; float val; const char* unit; };
    Pollutant pList[] = {
        {"PM2.5", data.pm25, "ug/m3"},
        {"PM10",  data.pm10, "ug/m3"},
        {"CO",    data.co,   "ug/m3"},
        {"NO2",   data.no2,  "ug/m3"},
        {"SO2",   data.so2,  "ug/m3"},
        {"O3",    data.o3,   "ug/m3"}
    };

    int startY = 120;
    int stepY = 27;
    for (int i = 0; i < 6; i++) {
        int y = startY + i * stepY;
        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TL_DATUM);
        _tft->drawString(pList[i].name, 235, y);

        char valBuf[16];
        snprintf(valBuf, sizeof(valBuf), "%.1f", pList[i].val);
        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TR_DATUM);
        _tft->drawString(valBuf, 412, y);

        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->setTextDatum(TL_DATUM);
        _tft->drawString(pList[i].unit, 418, y + 5);
    }
}

// =======================================================
// SCREEN 5: WEATHER DETAILS
// =======================================================
void WeatherUI::drawWeatherDetails(const WeatherData& data) {
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("DETAILED WEATHER MEASUREMENTS", 240, 44);

    // 2-Column Grid of cards
    int cardW = 222;
    int cardH = 226;
    int leftX = 14;
    int rightX = 244;
    int leftMid = leftX + cardW / 2;   // 125
    int rightMid = rightX + cardW / 2; // 355
    int cardY = 70;

    _tft->fillRoundRect(leftX, cardY, cardW, cardH, 8, COLOR_CARD);
    _tft->drawRoundRect(leftX, cardY, cardW, cardH, 8, COLOR_BORDER);

    _tft->fillRoundRect(rightX, cardY, cardW, cardH, 8, COLOR_CARD);
    _tft->drawRoundRect(rightX, cardY, cardW, cardH, 8, COLOR_BORDER);

    // Left Column details
    struct DetailItem { const char* label; char value[24]; };
    DetailItem leftItems[5];
    leftItems[0].label = "Humidity";
    snprintf(leftItems[0].value, 24, "%.0f%%", data.humidity);

    leftItems[1].label = "Pressure";
    snprintf(leftItems[1].value, 24, "%.0f hPa", data.pressure);

    leftItems[2].label = "Wind Speed";
    snprintf(leftItems[2].value, 24, "%.1f km/h", data.windSpeed);

    leftItems[3].label = "Wind Gust";
    snprintf(leftItems[3].value, 24, "%.1f km/h", data.windGust);

    leftItems[4].label = "Direction";
    snprintf(leftItems[4].value, 24, "%d" DEG_SYM " (%s)", data.windDirection, getWindDirectionStr(data.windDirection));

    // Right Column details
    DetailItem rightItems[5];
    rightItems[0].label = "Visibility";
    snprintf(rightItems[0].value, 24, "%.0f km", (data.visibility > 0) ? data.visibility : 10.0f);

    rightItems[1].label = "Cloud Cover";
    snprintf(rightItems[1].value, 24, "%.0f%%", data.cloudCover);

    rightItems[2].label = "Dew Point";
    snprintf(rightItems[2].value, 24, "%.1f" DEG_SYM "C", data.dewPoint);

    rightItems[3].label = "UV Index";
    snprintf(rightItems[3].value, 24, "%.1f", data.uvIndex);

    rightItems[4].label = "Rainfall";
    snprintf(rightItems[4].value, 24, "%.1f mm", data.rainAmount);

    for (int i = 0; i < 5; i++) {
        int y = cardY + 16 + i * 42;
        // Left item (Centered within Left Card)
        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(leftItems[i].label, leftMid, y);

        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->drawString(leftItems[i].value, leftMid, y + 14);

        if (i < 4) _tft->drawFastHLine(leftX + 12, y + 36, cardW - 24, COLOR_BORDER);

        // Right item (Centered within Right Card)
        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->drawString(rightItems[i].label, rightMid, y);

        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->drawString(rightItems[i].value, rightMid, y + 14);

        if (i < 4) _tft->drawFastHLine(rightX + 12, y + 36, cardW - 24, COLOR_BORDER);
    }
}

// =======================================================
// SCREEN 6: SUN & ENVIRONMENT
// =======================================================
void WeatherUI::drawSunEnvironment(const WeatherData& data) {
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("SUN & ENVIRONMENT", 240, 44);

    // Sun Schedule Card (Top, 3 centered columns)
    int cardY = 70;
    int cardH = 100;
    _tft->fillRoundRect(14, cardY, 452, cardH, 8, COLOR_CARD);
    _tft->drawRoundRect(14, cardY, 452, cardH, 8, COLOR_BORDER);

    int col3W = 452 / 3; // 150
    int c1X = 14 + col3W / 2;         // 89
    int c2X = 14 + col3W + col3W / 2; // 240
    int c3X = 14 + col3W * 2 + col3W / 2; // 391

    // Sunrise (Centered in col 1)
    WeatherIcons::drawSunriseIcon(*_tft, c1X - 10, cardY + 16);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("SUNRISE", c1X, cardY + 44);
    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(data.sunriseStr, c1X, cardY + 60);

    // Sunset (Centered in col 2)
    _tft->drawFastVLine(14 + col3W, cardY + 12, cardH - 24, COLOR_BORDER);
    WeatherIcons::drawSunsetIcon(*_tft, c2X - 10, cardY + 16);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("SUNSET", c2X, cardY + 44);
    _tft->setTextColor(COLOR_RED, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(data.sunsetStr, c2X, cardY + 60);

    // Day Length (Centered in col 3)
    _tft->drawFastVLine(14 + col3W * 2, cardY + 12, cardH - 24, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("DAY LENGTH", c3X, cardY + 44);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(data.dayLengthStr, c3X, cardY + 60);

    // Environmental Cards (Bottom 4 columns, already centered)
    int botY = 182;
    int botH = 114;
    _tft->fillRoundRect(14, botY, 452, botH, 8, COLOR_CARD);
    _tft->drawRoundRect(14, botY, 452, botH, 8, COLOR_BORDER);

    int colW = 452 / 4;
    // 1. UV Index
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("UV INDEX", 14 + colW / 2, botY + 18);
    char uvBuf[16];
    snprintf(uvBuf, sizeof(uvBuf), "%.1f", data.uvIndex);
    _tft->setTextColor(COLOR_PURPLE, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(uvBuf, 14 + colW / 2, botY + 44);

    // 2. Cloud Cover
    _tft->drawFastVLine(14 + colW, botY + 15, botH - 30, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("CLOUD COVER", 14 + colW + colW / 2, botY + 18);
    char cldBuf[16];
    snprintf(cldBuf, sizeof(cldBuf), "%.0f%%", data.cloudCover);
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(cldBuf, 14 + colW + colW / 2, botY + 44);

    // 3. Dew Point
    _tft->drawFastVLine(14 + colW * 2, botY + 15, botH - 30, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("DEW POINT", 14 + colW * 2 + colW / 2, botY + 18);
    char dpBuf[16];
    snprintf(dpBuf, sizeof(dpBuf), "%.0f" DEG_SYM "C", data.dewPoint);
    _tft->setTextColor(COLOR_BLUE, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(dpBuf, 14 + colW * 2 + colW / 2, botY + 44);

    // 4. Pressure
    _tft->drawFastVLine(14 + colW * 3, botY + 15, botH - 30, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("PRESSURE", 14 + colW * 3 + colW / 2, botY + 18);
    char pBuf[16];
    snprintf(pBuf, sizeof(pBuf), "%.0f", data.pressure);
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(pBuf, 14 + colW * 3 + colW / 2, botY + 44);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("hPa", 14 + colW * 3 + colW / 2, botY + 80);
}

// =======================================================
// SCREEN 7: SYSTEM STATUS & ALERTS
// =======================================================
void WeatherUI::drawSystemStatus(const WeatherData& data) {
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("SYSTEM STATUS & ALERTS", 240, 44);

    // System card (Centered lines at X=240)
    _tft->fillRoundRect(14, 70, 452, 145, 8, COLOR_CARD);
    _tft->drawRoundRect(14, 70, 452, 145, 8, COLOR_BORDER);

    char ipStr[48];
    snprintf(ipStr, sizeof(ipStr), "Wi-Fi: %s (%d dBm)", wifiMgr.getSSID(), wifiMgr.getRSSI());
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString(ipStr, 240, 80);

    char netBuf[48];
    uint32_t freeHeap = ESP.getFreeHeap();
    snprintf(netBuf, sizeof(netBuf), "IP: %s | RAM: %u KB", wifiMgr.getIP().c_str(), freeHeap / 1024);
    _tft->drawString(netBuf, 240, 105);

    char wdtBuf[48];
    snprintf(wdtBuf, sizeof(wdtBuf), "Watchdog: Active (24x7 Hardware)");
    _tft->setTextColor(COLOR_GREEN, COLOR_CARD);
    _tft->drawString(wdtBuf, 240, 130);

    char sysBuf[48];
    snprintf(sysBuf, sizeof(sysBuf), "Display: 3.5\" TFT (40MHz SPI)");
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->drawString(sysBuf, 240, 155);

    char apiBuf[48];
    snprintf(apiBuf, sizeof(apiBuf), "API: Open-Meteo (%s)", data.valid ? "Connected" : "Pending");
    _tft->setTextColor(data.valid ? COLOR_GREEN : COLOR_RED, COLOR_CARD);
    _tft->drawString(apiBuf, 240, 180);

    // Weather Alerts Card (Bottom, Centered at X=240)
    _tft->fillRoundRect(14, 226, 452, 70, 8, COLOR_CARD);
    _tft->drawRoundRect(14, 226, 452, 70, 8, COLOR_BORDER);

    _tft->setTextColor(COLOR_GREEN, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("NO ACTIVE WEATHER ALERTS", 240, 261);
}

void WeatherUI::drawWrappedText(const char* text, int centerX, int startY, int maxW, int lineH, int maxLines, uint16_t color, uint16_t bg, uint8_t textSize) {
    if (!text || strlen(text) == 0) return;
    _tft->setTextColor(color, bg);
    _tft->setTextSize(textSize);
    _tft->setTextDatum(TC_DATUM);

    int charW = (textSize == 1) ? 6 : 12;
    int maxCharsPerLine = max(10, maxW / charW);

    const char* p = text;
    int line = 0;
    char lineBuf[96];

    while (*p && line < maxLines) {
        while (*p == ' ') p++;
        if (*p == '\0') break;

        int len = strlen(p);
        if (len <= maxCharsPerLine) {
            strncpy(lineBuf, p, sizeof(lineBuf) - 1);
            lineBuf[sizeof(lineBuf) - 1] = '\0';
            p += len;
        } else {
            int breakIdx = maxCharsPerLine;
            while (breakIdx > 0 && p[breakIdx] != ' ') {
                breakIdx--;
            }
            if (breakIdx == 0) {
                breakIdx = maxCharsPerLine;
            }
            int copyLen = min(breakIdx, (int)sizeof(lineBuf) - 1);
            strncpy(lineBuf, p, copyLen);
            lineBuf[copyLen] = '\0';
            p += breakIdx;
            if (*p == ' ') p++;
        }

        _tft->drawString(lineBuf, centerX, startY + line * lineH);
        line++;
    }
}

void WeatherUI::drawHourlyForecastLate(const WeatherData& data) {
    // Header (Centered at 240)
    _tft->setTextColor(COLOR_TEXT, COLOR_BG);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("HOURLY FORECAST (HOURS 7 - 12)", 240, 44);

    int colW = 72;
    int gap = 5;
    int startX = 11;
    int cardY = 72;
    int cardH = 224;

    for (int i = 0; i < 6; i++) {
        int idx = i + 6;
        int x = startX + i * (colW + gap);
        int midX = x + colW / 2;

        // Column Card
        _tft->fillRoundRect(x, cardY, colW, cardH, 6, COLOR_CARD);
        _tft->drawRoundRect(x, cardY, colW, cardH, 6, COLOR_BORDER);

        if (idx < HOURLY_HOURS_COUNT) {
            const HourlyPoint& hp = data.hourly[idx];

            // Time (Centered)
            _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
            _tft->setTextSize(2);
            _tft->setTextDatum(TC_DATUM);
            _tft->drawString(hp.timeStr, midX, cardY + 10);

            // Divider
            _tft->drawFastHLine(x + 6, cardY + 34, colW - 12, COLOR_BORDER);

            // Weather Icon (Centered)
            WeatherIcons::drawWeatherIcon(*_tft, midX, cardY + 68, hp.weatherCode, false, 1);

            // Temperature (Centered)
            char tBuf[16];
            snprintf(tBuf, sizeof(tBuf), "%.0f" DEG_SYM, hp.temp);
            _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
            _tft->setTextSize(2);
            _tft->drawString(tBuf, midX, cardY + 112);

            // Divider
            _tft->drawFastHLine(x + 6, cardY + 144, colW - 12, COLOR_BORDER);

            // Rain Probability (Centered)
            WeatherIcons::drawDropIcon(*_tft, midX - 4, cardY + 158, COLOR_BLUE);
            char rBuf[16];
            snprintf(rBuf, sizeof(rBuf), "%d%%", hp.rainProb);
            _tft->setTextColor(COLOR_BLUE, COLOR_CARD);
            _tft->setTextSize(2);
            _tft->drawString(rBuf, midX, cardY + 180);
        }
    }
}

void WeatherUI::drawWeatherChart(const WeatherData& data) {
    // Header
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("24-HR TEMPERATURE & RAIN TREND", 240, 61);

    int chartX = 14;
    int chartY = 84;
    int chartW = 452;
    int chartH = 152;
    _tft->fillRoundRect(chartX, chartY, chartW, chartH, 6, COLOR_CARD);
    _tft->drawRoundRect(chartX, chartY, chartW, chartH, 6, COLOR_BORDER);

    float minT = 999.0f;
    float maxT = -999.0f;
    int maxRainProb = 0;
    for (int i = 0; i < HOURLY_HOURS_COUNT; i++) {
        if (data.hourly[i].temp < minT) minT = data.hourly[i].temp;
        if (data.hourly[i].temp > maxT) maxT = data.hourly[i].temp;
        if (data.hourly[i].rainProb > maxRainProb) maxRainProb = data.hourly[i].rainProb;
    }
    if (maxT <= minT) maxT = minT + 2.0f;
    float rangeT = maxT - minT;

    // Horizontal grid lines
    for (int g = 1; g <= 3; g++) {
        int gy = chartY + 15 + (chartH - 45) * g / 4;
        _tft->drawFastHLine(chartX + 10, gy, chartW - 20, COLOR_BORDER);
    }

    int plotLeft = chartX + 22;
    int plotRight = chartX + chartW - 22;
    int plotTop = chartY + 22;
    int plotBottom = chartY + chartH - 32;
    int plotH = plotBottom - plotTop;

    int prevPx = 0, prevPy = 0;

    for (int i = 0; i < HOURLY_HOURS_COUNT; i++) {
        int px = plotLeft + i * (plotRight - plotLeft) / (HOURLY_HOURS_COUNT - 1);
        float norm = (data.hourly[i].temp - minT) / rangeT;
        int py = plotBottom - (int)(norm * plotH);

        // Rain Probability Column Bar
        int rProb = data.hourly[i].rainProb;
        if (rProb > 0) {
            int barH = (rProb * 32) / 100;
            if (barH < 3) barH = 3;
            _tft->fillRoundRect(px - 5, plotBottom - barH + 6, 10, barH, 2, COLOR_BLUE);
        }

        // Connecting Line for Temperature
        if (i > 0) {
            _tft->drawLine(prevPx, prevPy, px, py, COLOR_ACCENT);
            _tft->drawLine(prevPx, prevPy + 1, px, py + 1, COLOR_ACCENT);
        }

        // Node circle
        _tft->fillCircle(px, py, 3, COLOR_ORANGE);

        // Time labels on X-axis (every 2 hours)
        if (i % 2 == 0 || i == HOURLY_HOURS_COUNT - 1) {
            _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
            _tft->setTextSize(1);
            _tft->setTextDatum(TC_DATUM);
            _tft->drawString(data.hourly[i].timeStr, px, chartY + chartH - 18);
        }

        prevPx = px;
        prevPy = py;
    }

    char highBuf[24], lowBuf[24];
    snprintf(highBuf, sizeof(highBuf), "Max %.0f" DEG_SYM "C", maxT);
    snprintf(lowBuf, sizeof(lowBuf), "Min %.0f" DEG_SYM "C", minT);
    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TL_DATUM);
    _tft->drawString(highBuf, chartX + 16, chartY + 8);
    _tft->setTextColor(COLOR_CYAN, COLOR_CARD);
    _tft->setTextDatum(TR_DATUM);
    _tft->drawString(lowBuf, chartX + chartW - 16, chartY + 8);

    // Summary Card
    _tft->fillRoundRect(14, 242, 452, 58, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 242, 452, 58, 6, COLOR_BORDER);

    char sumBuf1[48], sumBuf2[48];
    snprintf(sumBuf1, sizeof(sumBuf1), "Temperature Swing: %.1f" DEG_SYM "C (Diurnal Delta)", maxT - minT);
    snprintf(sumBuf2, sizeof(sumBuf2), "Precipitation Window: %d%% Peak Rain Probability", maxRainProb);

    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString(sumBuf1, 240, 249);

    _tft->setTextColor(maxRainProb > 30 ? COLOR_BLUE : COLOR_GREEN, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString(sumBuf2, 240, 277);
}

void WeatherUI::drawWindRadar(const WeatherData& data) {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("WIND & ATMOSPHERIC DYNAMICS", 240, 61);

    int w3 = 145;
    // Card 1: Wind Speed
    _tft->fillRoundRect(14, 85, w3, 100, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 85, w3, 100, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("SUSTAINED WIND", 14 + w3/2, 95);
    char wsBuf[16];
    snprintf(wsBuf, sizeof(wsBuf), "%.1f", data.windSpeed);
    _tft->setTextColor(COLOR_CYAN, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(wsBuf, 14 + w3/2, 115);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("km/h (10m agl)", 14 + w3/2, 155);

    // Card 2: Wind Gust
    _tft->fillRoundRect(167, 85, w3, 100, 6, COLOR_CARD);
    _tft->drawRoundRect(167, 85, w3, 100, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("PEAK GUSTS", 167 + w3/2, 95);
    char wgBuf[16];
    snprintf(wgBuf, sizeof(wgBuf), "%.1f", data.windGust);
    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(wgBuf, 167 + w3/2, 115);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("km/h Maximum", 167 + w3/2, 155);

    // Card 3: Wind Bearing
    _tft->fillRoundRect(320, 85, w3, 100, 6, COLOR_CARD);
    _tft->drawRoundRect(320, 85, w3, 100, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("WIND DIRECTION", 320 + w3/2, 95);
    char dirBuf[16];
    snprintf(dirBuf, sizeof(dirBuf), "%d%s %s", data.windDirection, DEG_SYM, getWindDirectionStr(data.windDirection));
    _tft->setTextColor(COLOR_GREEN, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(dirBuf, 320 + w3/2, 122);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Compass Heading", 320 + w3/2, 155);

    // Card 4: Pressure
    _tft->fillRoundRect(14, 193, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 193, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("BAROMETRIC PRESSURE", 125, 203);
    char presBuf[20];
    snprintf(presBuf, sizeof(presBuf), "%.0f hPa", data.pressure);
    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(presBuf, 125, 222);
    _tft->setTextColor(COLOR_GREEN, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Stable Atmospheric Level", 125, 265);

    // Card 5: Beaufort Scale
    _tft->fillRoundRect(244, 193, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(244, 193, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("BEAUFORT WIND SCALE", 355, 203);

    const char* bftRating = "Calm (Force 0)";
    if (data.windSpeed > 38) bftRating = "Strong Breeze (Force 6)";
    else if (data.windSpeed > 28) bftRating = "Fresh Breeze (Force 5)";
    else if (data.windSpeed > 19) bftRating = "Moderate Breeze (Force 4)";
    else if (data.windSpeed > 11) bftRating = "Gentle Breeze (Force 3)";
    else if (data.windSpeed > 5)  bftRating = "Light Breeze (Force 2)";

    _tft->setTextColor(COLOR_YELLOW, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(bftRating, 355, 225);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Safe Outdoor Dynamics", 355, 265);
}

void WeatherUI::drawPrecipMoisture(const WeatherData& data) {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("PRECIPITATION & MOISTURE RADAR", 240, 61);

    // Card 1: Rain Probability
    _tft->fillRoundRect(14, 85, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 85, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("PRECIPITATION CHANCE", 125, 95);
    char rpBuf[16];
    snprintf(rpBuf, sizeof(rpBuf), "%d%%", data.rainProbability);
    _tft->setTextColor(COLOR_BLUE, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(rpBuf, 125, 115);
    _tft->setTextColor(data.rainProbability > 40 ? COLOR_ORANGE : COLOR_GREEN, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString(data.rainProbability > 40 ? "Rain Likely Today" : "Low Chance of Rain", 125, 155);

    // Card 2: Rain Accumulation
    _tft->fillRoundRect(244, 85, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(244, 85, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("RAINFALL ACCUMULATION", 355, 95);
    char raBuf[16];
    snprintf(raBuf, sizeof(raBuf), "%.1f mm", data.rainAmount);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(raBuf, 355, 115);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Total Expected Today", 355, 155);

    // Card 3: Relative Humidity
    _tft->fillRoundRect(14, 195, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 195, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("RELATIVE HUMIDITY", 125, 205);
    char rhBuf[16];
    snprintf(rhBuf, sizeof(rhBuf), "%.0f%%", data.humidity);
    _tft->setTextColor(COLOR_GREEN, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(rhBuf, 125, 225);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Optimal Indoor Comfort Band", 125, 265);

    // Card 4: Dew Point Comfort
    _tft->fillRoundRect(244, 195, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(244, 195, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("DEW POINT & COMFORT", 355, 205);
    char dpBuf[16];
    snprintf(dpBuf, sizeof(dpBuf), "%.1f" DEG_SYM "C", data.dewPoint);
    _tft->setTextColor(COLOR_YELLOW, COLOR_CARD);
    _tft->setTextSize(3);
    _tft->drawString(dpBuf, 355, 225);
    const char* dpText = (data.dewPoint < 16) ? "Comfortable & Dry Air" : (data.dewPoint < 22 ? "Moderate Humidity" : "Muggy Air");
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString(dpText, 355, 265);
}

void WeatherUI::drawUvSolar(const WeatherData& data) {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("SOLAR & UV RADIATION ADVISORY", 240, 61);

    // Left Hero Card
    _tft->fillRoundRect(14, 85, 190, 215, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 85, 190, 215, 6, COLOR_BORDER);

    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("UV INDEX", 109, 97);

    char uvBuf[12];
    snprintf(uvBuf, sizeof(uvBuf), "%.1f", data.uvIndex);
    uint16_t uvCol = COLOR_GREEN;
    const char* uvCat = "LOW RISK";
    const char* spfRec = "SPF 15 Recommended";
    const char* expTime = "60+ Mins Safe Sun";

    if (data.uvIndex >= 11.0f) {
        uvCol = COLOR_PURPLE;
        uvCat = "EXTREME DANGER";
        spfRec = "SPF 50+ Required";
        expTime = "< 15 Mins Safe";
    } else if (data.uvIndex >= 8.0f) {
        uvCol = COLOR_RED;
        uvCat = "VERY HIGH RISK";
        spfRec = "SPF 50+ Required";
        expTime = "15 - 25 Mins Safe";
    } else if (data.uvIndex >= 6.0f) {
        uvCol = COLOR_ORANGE;
        uvCat = "HIGH RISK";
        spfRec = "SPF 30+ Required";
        expTime = "25 - 35 Mins Safe";
    } else if (data.uvIndex >= 3.0f) {
        uvCol = COLOR_YELLOW;
        uvCat = "MODERATE RISK";
        spfRec = "SPF 15 - 30 Advised";
        expTime = "45 Mins Safe";
    }

    _tft->setTextColor(uvCol, COLOR_CARD);
    _tft->setTextSize(4);
    _tft->drawString(uvBuf, 109, 126);

    _tft->fillRoundRect(24, 182, 170, 32, 4, uvCol);
    _tft->setTextColor(COLOR_CARD, uvCol);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString(uvCat, 109, 198);

    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("Global Solar Standard", 109, 255);

    // Right Cards
    _tft->fillRoundRect(212, 85, 254, 66, 6, COLOR_CARD);
    _tft->drawRoundRect(212, 85, 254, 66, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("SUN PROTECTION FACTOR", 339, 93);
    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(spfRec, 339, 115);

    _tft->fillRoundRect(212, 160, 254, 66, 6, COLOR_CARD);
    _tft->drawRoundRect(212, 160, 254, 66, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("MAX SAFE UNPROTECTED TIME", 339, 168);
    _tft->setTextColor(COLOR_CYAN, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(expTime, 339, 190);

    _tft->fillRoundRect(212, 234, 254, 66, 6, COLOR_CARD);
    _tft->drawRoundRect(212, 234, 254, 66, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("PROTECTION ADVISORY", 339, 242);
    _tft->setTextColor(COLOR_GREEN, COLOR_CARD);
    _tft->setTextSize(2);
}

void WeatherUI::drawMoonAstronomy(const WeatherData& data) {
    // Header
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("ASTRONOMY & LUNAR PHASE RADAR", 240, 61);

    time_t epoch = timeMgr.getEpochTime();
    time_t utc = (epoch > 19800) ? (epoch - 19800) : epoch;
    double diff = (double)(utc - 947182440);
    double cycle = 2551442.8;
    double phaseNorm = fmod(diff, cycle) / cycle;
    if (phaseNorm < 0.0) phaseNorm += 1.0;

    int moonAgeDays = (int)(phaseNorm * 29.53);
    int illumination = (int)((1.0 - cos(phaseNorm * 2.0 * 3.14159265)) / 2.0 * 100.0);

    const char* phaseName = "WAXING GIBBOUS";
    if (phaseNorm < 0.03 || phaseNorm >= 0.97) phaseName = "NEW MOON";
    else if (phaseNorm < 0.22) phaseName = "WAXING CRESCENT";
    else if (phaseNorm < 0.28) phaseName = "FIRST QUARTER";
    else if (phaseNorm < 0.47) phaseName = "WAXING GIBBOUS";
    else if (phaseNorm < 0.53) phaseName = "FULL MOON";
    else if (phaseNorm < 0.72) phaseName = "WANING GIBBOUS";
    else if (phaseNorm < 0.78) phaseName = "LAST QUARTER";
    else phaseName = "WANING CRESCENT";

    // Left Lunar Visual Card
    _tft->fillRoundRect(14, 84, 210, 216, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 84, 210, 216, 6, COLOR_BORDER);

    int moonCX = 119;
    int moonCY = 142;
    int moonR = 34;

    _tft->fillCircle(moonCX, moonCY, moonR, COLOR_CARD_HL);
    if (illumination > 15) {
        _tft->fillCircle(moonCX, moonCY, moonR, TFT_WHITE);
        if (phaseNorm < 0.5) {
            int offset = (int)((1.0 - (illumination / 100.0)) * moonR * 2);
            _tft->fillCircle(moonCX - offset, moonCY, moonR, COLOR_CARD_HL);
        } else {
            int offset = (int)((1.0 - (illumination / 100.0)) * moonR * 2);
            _tft->fillCircle(moonCX + offset, moonCY, moonR, COLOR_CARD_HL);
        }
    }
    _tft->drawCircle(moonCX, moonCY, moonR, COLOR_BORDER);

    _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString(phaseName, moonCX, 192);

    char illumBuf[32];
    snprintf(illumBuf, sizeof(illumBuf), "%d%% Illumination (Day %d)", illumination, moonAgeDays);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString(illumBuf, moonCX, 218);

    char nextMoonBuf[32];
    int daysToFull = (int)((0.5 - phaseNorm) * 29.53);
    if (daysToFull < 0) daysToFull += 30;
    snprintf(nextMoonBuf, sizeof(nextMoonBuf), "Next Full Moon in %d Days", daysToFull);
    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->drawString(nextMoonBuf, moonCX, 275);

    // Right Card 1: Stargazing Conditions (Y=84)
    _tft->fillRoundRect(232, 84, 234, 104, 6, COLOR_CARD);
    _tft->drawRoundRect(232, 84, 234, 104, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("NIGHT SKY & STARGAZING", 349, 94);

    int skyScore = 100 - (int)(data.cloudCover * 0.6f + data.humidity * 0.15f + (data.aqi > 100 ? 20 : 0));
    if (skyScore < 10) skyScore = 10;
    if (skyScore > 99) skyScore = 99;

    char skyBuf[32];
    snprintf(skyBuf, sizeof(skyBuf), "%d%% RATING", skyScore);
    uint16_t skyCol = (skyScore >= 75) ? COLOR_GREEN : ((skyScore >= 50) ? COLOR_YELLOW : COLOR_ORANGE);
    _tft->setTextColor(skyCol, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(skyBuf, 349, 118);

    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    const char* skyDesc = (skyScore >= 75) ? "Pristine Deep-Sky Clarity" : (skyScore >= 50 ? "Moderate Atmospheric Haze" : "Overcast / High Cloud Cover");
    _tft->drawString(skyDesc, 349, 155);

    // Right Card 2: Twilight (Y=196)
    _tft->fillRoundRect(232, 196, 234, 104, 6, COLOR_CARD);
    _tft->drawRoundRect(232, 196, 234, 104, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("GOLDEN & BLUE HOUR TWILIGHT", 349, 206);

    _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(data.sunsetStr, 349, 230);

    _tft->setTextColor(COLOR_CYAN, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Optimal Photography Light", 349, 268);
}

void WeatherUI::drawRegionalMetros(const WeatherData& data) {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("REGIONAL METROS WEATHER RADAR", 240, 61);

    for (int i = 0; i < 4; i++) {
        int cardX = (i % 2 == 0) ? 14 : 244;
        int cardY = (i < 2) ? 85 : 195;
        int cardCX = cardX + 111;

        _tft->fillRoundRect(cardX, cardY, 222, 105, 6, COLOR_CARD);
        _tft->drawRoundRect(cardX, cardY, 222, 105, 6, COLOR_BORDER);

        const MetroPoint& mp = data.metros[i];

        _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(mp.city, cardCX, cardY + 10);

        _tft->drawFastHLine(cardX + 14, cardY + 32, 194, COLOR_BORDER);

        WeatherIcons::drawWeatherIcon(*_tft, cardX + 38, cardY + 68, mp.weatherCode, false, 1);

        char tBuf[12];
        snprintf(tBuf, sizeof(tBuf), "%.1f" DEG_SYM "C", mp.temp);
        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(3);
        _tft->setTextDatum(TL_DATUM);
        _tft->drawString(tBuf, cardX + 76, cardY + 44);

        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->drawString(WeatherIcons::getWeatherCondition(mp.weatherCode), cardX + 78, cardY + 80);
    }
}

void WeatherUI::drawLivingIndex(const WeatherData& data) {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("OUTDOOR & LIVING COMFORT INDEX", 240, 61);

    // Card 1: Sports & Running
    _tft->fillRoundRect(14, 85, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 85, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("OUTDOOR RUNNING & SPORTS", 125, 95);

    const char* sportStatus = (data.aqi <= 100 && data.temperature < 35) ? "EXCELLENT" : (data.aqi <= 200 ? "MODERATE" : "CAUTION");
    uint16_t sportColor = (data.aqi <= 100) ? COLOR_GREEN : (data.aqi <= 200 ? COLOR_YELLOW : COLOR_RED);
    _tft->setTextColor(sportColor, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(sportStatus, 125, 120);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Optimal Jogging Conditions", 125, 155);

    // Card 2: Highway & Driving Safety
    _tft->fillRoundRect(244, 85, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(244, 85, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("HIGHWAY & DRIVING SAFETY", 355, 95);

    const char* driveStatus = (data.visibility >= 8.0f) ? "CLEAR VISIBILITY" : (data.visibility >= 4.0f ? "MODERATE FOG" : "LOW VISIBILITY");
    uint16_t driveColor = (data.visibility >= 8.0f) ? COLOR_CYAN : COLOR_ORANGE;
    _tft->setTextColor(driveColor, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(driveStatus, 355, 120);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Safe Road Traversal", 355, 155);

    // Card 3: Clothes Drying
    _tft->fillRoundRect(14, 195, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 195, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("LAUNDRY CLOTHES DRYING", 125, 205);

    const char* dryStatus = (data.rainProbability < 20 && data.humidity < 60) ? "FAST DRYING (< 2H)" : (data.rainProbability < 40 ? "NORMAL DRYING" : "RAIN RISK");
    uint16_t dryColor = (data.rainProbability < 20) ? COLOR_YELLOW : COLOR_ORANGE;
    _tft->setTextColor(dryColor, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(dryStatus, 125, 230);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Low Atmospheric Moisture", 125, 265);

    // Card 4: Car Wash Index
    _tft->fillRoundRect(244, 195, 222, 105, 6, COLOR_CARD);
    _tft->drawRoundRect(244, 195, 222, 105, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->setTextDatum(TC_DATUM);
    _tft->drawString("VEHICLE & CAR WASH", 355, 205);

    const char* washStatus = (data.rainProbability < 25) ? "IDEAL FOR WASH" : "SKIP - RAIN LIKELY";
    uint16_t washColor = (data.rainProbability < 25) ? COLOR_GREEN : COLOR_RED;
    _tft->setTextColor(washColor, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->drawString(washStatus, 355, 230);
    _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
    _tft->setTextSize(1);
    _tft->drawString("Weather Stability Index", 355, 265);
}

void WeatherUI::drawNewsScreen(int pageIndex) {
    int startIdx = pageIndex * 3;
    if (startIdx >= NEWS_ARTICLES_COUNT) return;

    // 3 Cards stacked: Y=38 (H=85), Y=128 (H=85), Y=218 (H=85)
    int cardY[3] = {38, 128, 218};
    int cardH = 85;
    int cardW = 456;
    int cardX = 12;

    for (int k = 0; k < 3; k++) {
        int idx = startIdx + k;
        if (idx >= NEWS_ARTICLES_COUNT) break;

        const NewsArticle& a = newsData.articles[idx];
        int cy = cardY[k];

        // Card Surface & Border
        _tft->fillRoundRect(cardX, cy, cardW, cardH, 6, COLOR_CARD);
        _tft->drawRoundRect(cardX, cy, cardW, cardH, 6, COLOR_BORDER);

        // Top Meta Row inside Card
        // Left: Source
        char srcBuf[48];
        snprintf(srcBuf, sizeof(srcBuf), "[ %s ]", a.source);
        _tft->setTextColor(COLOR_ORANGE, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->setTextDatum(TL_DATUM);
        _tft->drawString(srcBuf, cardX + 10, cy + 6);

        // Right: Story Number
        char storyBuf[24];
        snprintf(storyBuf, sizeof(storyBuf), "STORY %d/6", idx + 1);
        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextDatum(TR_DATUM);
        _tft->drawString(storyBuf, cardX + cardW - 10, cy + 6);

        // Thin Separator line
        _tft->drawFastHLine(cardX + 8, cy + 18, cardW - 16, COLOR_BORDER);

        // Headline Title (Centered, wrapped, max 2 lines)
        drawWrappedText(a.title, 240, cy + 22, 436, 17, 2, COLOR_TEXT, COLOR_CARD, 2);

        // Short Summary snippet (Centered at cy + 64)
        char descSnippet[84];
        strncpy(descSnippet, a.description, sizeof(descSnippet) - 1);
        descSnippet[sizeof(descSnippet) - 1] = '\0';
        if (strlen(a.description) > 68) {
            descSnippet[65] = '.';
            descSnippet[66] = '.';
            descSnippet[67] = '.';
            descSnippet[68] = '\0';
        }
        _tft->setTextColor(COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(descSnippet, 240, cy + 64);
    }
}

void WeatherUI::drawMarketScreen() {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("INDIAN STOCK MARKET - TOP SHARES", 240, 61);

    int rowY[3] = {84, 154, 224};

    for (int i = 0; i < 6; i++) {
        int cardX = (i % 2 == 0) ? 14 : 244;
        int cardY = rowY[i / 2];
        int cardCX = cardX + 111;

        _tft->fillRoundRect(cardX, cardY, 222, 64, 6, COLOR_CARD);
        _tft->drawRoundRect(cardX, cardY, 222, 64, 6, COLOR_BORDER);

        const StockQuote& sq = marketData.stocks[i];

        _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(sq.symbol, cardCX, cardY + 8);

        char quoteBuf[36];
        bool isUp = (sq.changePct >= 0.0f);
        uint16_t changeCol = isUp ? COLOR_GREEN : COLOR_RED;

        if (sq.price >= 10000.0f) {
            snprintf(quoteBuf, sizeof(quoteBuf), "%.0f (%s%.2f%%)", sq.price, isUp ? "+" : "", sq.changePct);
        } else {
            snprintf(quoteBuf, sizeof(quoteBuf), "Rs.%.2f (%s%.2f%%)", sq.price, isUp ? "+" : "", sq.changePct);
        }

        _tft->setTextColor(changeCol, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(quoteBuf, cardCX, cardY + 34);
    }
}

void WeatherUI::drawCommoditiesScreen() {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("COMMODITIES & CURRENCIES RADAR", 240, 61);

    for (int i = 0; i < COMMODITIES_COUNT; i++) {
        int cardX = (i % 2 == 0) ? 14 : 244;
        int cardY = (i < 2) ? 85 : 195;
        int cardCX = cardX + 111;

        _tft->fillRoundRect(cardX, cardY, 222, 105, 6, COLOR_CARD);
        _tft->drawRoundRect(cardX, cardY, 222, 105, 6, COLOR_BORDER);

        const CommodityQuote& cq = marketData.commodities[i];

        // Commodity Symbol
        _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(cq.symbol, cardCX, cardY + 10);

        _tft->drawFastHLine(cardX + 14, cardY + 32, 194, COLOR_BORDER);

        // Price
        char priceBuf[24];
        if (cq.isINR) {
            if (cq.price >= 1000.0f) {
                snprintf(priceBuf, sizeof(priceBuf), "Rs. %.0f", cq.price);
            } else {
                snprintf(priceBuf, sizeof(priceBuf), "Rs. %.2f", cq.price);
            }
        } else {
            snprintf(priceBuf, sizeof(priceBuf), "$ %.2f", cq.price);
        }

        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(3);
        _tft->drawString(priceBuf, cardCX, cardY + 42);

        // Change & Unit
        char subBuf[36];
        bool isUp = (cq.changePct >= 0.0f);
        uint16_t chgCol = isUp ? COLOR_GREEN : COLOR_RED;
        snprintf(subBuf, sizeof(subBuf), "%s%.2f%%  |  %s", isUp ? "+" : "", cq.changePct, cq.unit);

        _tft->setTextColor(chgCol, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->drawString(subBuf, cardCX, cardY + 80);
    }
}

void WeatherUI::drawWorldClocksScreen() {
    _tft->fillRoundRect(14, 44, 452, 34, 6, COLOR_CARD);
    _tft->drawRoundRect(14, 44, 452, 34, 6, COLOR_BORDER);
    _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
    _tft->setTextSize(2);
    _tft->setTextDatum(MC_DATUM);
    _tft->drawString("GLOBAL FINANCIAL CAPITALS - WORLD TIME", 240, 61);

    time_t epoch = timeMgr.getEpochTime();
    time_t utc = (epoch > 19800) ? (epoch - 19800) : epoch;

    struct CityClock {
        const char* name;
        const char* tz;
        int32_t offsetSec;
        int openMin;
        int closeMin;
    };

    CityClock cities[4] = {
        {"NEW YORK", "EDT (UTC-4)", -14400, 9 * 60 + 30, 16 * 60},
        {"LONDON",   "BST (UTC+1)",   3600, 8 * 60,      16 * 60 + 30},
        {"DUBAI",    "GST (UTC+4)",  14400, 10 * 60,     15 * 60},
        {"TOKYO",    "JST (UTC+9)",  32400, 9 * 60,      15 * 60}
    };

    const char* days[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

    for (int i = 0; i < 4; i++) {
        int cardX = (i % 2 == 0) ? 14 : 244;
        int cardY = (i < 2) ? 85 : 195;
        int cardCX = cardX + 111;

        _tft->fillRoundRect(cardX, cardY, 222, 105, 6, COLOR_CARD);
        _tft->drawRoundRect(cardX, cardY, 222, 105, 6, COLOR_BORDER);

        time_t cityTime = utc + cities[i].offsetSec;
        struct tm* tmInfo = gmtime(&cityTime);

        // Header: City Name
        _tft->setTextColor(COLOR_ACCENT, COLOR_CARD);
        _tft->setTextSize(2);
        _tft->setTextDatum(TC_DATUM);
        _tft->drawString(cities[i].name, cardCX, cardY + 10);

        _tft->drawFastHLine(cardX + 14, cardY + 32, 194, COLOR_BORDER);

        // Time (12-hour AM/PM)
        int h = tmInfo->tm_hour;
        int m = tmInfo->tm_min;
        int h12 = h % 12;
        if (h12 == 0) h12 = 12;
        const char* ampm = (h >= 12) ? "PM" : "AM";

        char timeBuf[16];
        snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d %s", h12, m, ampm);

        _tft->setTextColor(COLOR_TEXT, COLOR_CARD);
        _tft->setTextSize(3);
        _tft->drawString(timeBuf, cardCX, cardY + 42);

        // Market open status
        int totalMin = h * 60 + m;
        bool isWeekend = (tmInfo->tm_wday == 0 || tmInfo->tm_wday == 6);
        bool isOpen = (!isWeekend && totalMin >= cities[i].openMin && totalMin < cities[i].closeMin);

        char subBuf[36];
        const char* dayStr = (tmInfo->tm_wday >= 0 && tmInfo->tm_wday < 7) ? days[tmInfo->tm_wday] : "";
        snprintf(subBuf, sizeof(subBuf), "%s * %s (%s)", dayStr, isOpen ? "OPEN" : "CLOSED", cities[i].tz);

        _tft->setTextColor(isOpen ? COLOR_GREEN : COLOR_MUTED, COLOR_CARD);
        _tft->setTextSize(1);
        _tft->drawString(subBuf, cardCX, cardY + 80);
    }
}

void WeatherUI::showScreen(WeatherScreen screen, const WeatherData& data) {
    // Fill only the content area below the top bar (35 to 308) to prevent top bar flicker
    _tft->fillRect(0, 35, SCREEN_WIDTH, SCREEN_HEIGHT - 35, COLOR_BG);

    // Update top bar in-place without wiping
    drawTopBar(data);

    switch (screen) {
        // 1. Forecast Timeline (Screens 1 - 5)
        case SCREEN_CURRENT:
            drawCurrentWeather(data);
            break;
        case SCREEN_HOURLY:
            drawHourlyForecast(data);
            break;
        case SCREEN_HOURLY_2:
            drawHourlyForecastLate(data);
            break;
        case SCREEN_CHART:
            drawWeatherChart(data);
            break;
        case SCREEN_DAILY:
            drawDailyForecast(data);
            break;

        // 2. Atmospheric & Environmental Health (Screens 6 - 11)
        case SCREEN_DETAILS:
            drawWeatherDetails(data);
            break;
        case SCREEN_WIND_RADAR:
            drawWindRadar(data);
            break;
        case SCREEN_PRECIP_MOISTURE:
            drawPrecipMoisture(data);
            break;
        case SCREEN_AQI:
            drawAirQuality(data);
            break;
        case SCREEN_UV_SOLAR:
            drawUvSolar(data);
            break;
        case SCREEN_SUN:
            drawSunEnvironment(data);
            break;

        // 3. Astronomy & Living Indices (Screens 12 - 14)
        case SCREEN_MOON_ASTRONOMY:
            drawMoonAstronomy(data);
            break;
        case SCREEN_REGIONAL_METROS:
            drawRegionalMetros(data);
            break;
        case SCREEN_LIVING_INDEX:
            drawLivingIndex(data);
            break;

        // 4. India Top Headlines News (Screens 15 - 16, 3 news per page)
        case SCREEN_NEWS_1:
            drawNewsScreen(0); // Stories 1, 2, 3
            break;
        case SCREEN_NEWS_2:
            drawNewsScreen(1); // Stories 4, 5, 6
            break;

        // 5. Financial Markets, Commodities & Global World Time (Screens 17 - 20)
        case SCREEN_MARKET:
            drawMarketScreen();
            break;
        case SCREEN_COMMODITIES:
            drawCommoditiesScreen();
            break;
        case SCREEN_WORLD_CLOCKS:
            drawWorldClocksScreen();
            break;
        case SCREEN_SYSTEM:
            drawSystemStatus(data);
            break;

        default:
            drawCurrentWeather(data);
            break;
    }

    drawBottomIndicator(screen);
}
