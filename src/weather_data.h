#pragma once
#include <Arduino.h>

#define HOURLY_HOURS_COUNT  12
#define DAILY_DAYS_COUNT    5

struct HourlyPoint {
    char timeStr[8];    // e.g. "10 PM" or "NOW"
    float temp;         // °C
    int rainProb;       // %
    int humidity;       // %
    float windSpeed;    // km/h
    int weatherCode;    // WMO code
};

struct DailyPoint {
    char dayName[12];   // e.g. "TODAY", "WED", "THU"
    float tempMin;      // °C
    float tempMax;      // °C
    int rainProb;       // %
    float rainSum;      // mm
    int weatherCode;    // WMO code
};

struct MetroPoint {
    char city[12];      // "DELHI", "MUMBAI", "BENGALURU", "KOLKATA"
    float temp;
    int weatherCode;
};

struct WeatherData {
    // Current
    float temperature;
    float feelsLike;
    float tempMin;
    float tempMax;

    float humidity;
    float pressure;

    float windSpeed;
    float windGust;
    int windDirection;

    float visibility;
    float cloudCover;
    float dewPoint;
    float uvIndex;

    int rainProbability;
    float rainAmount;

    char sunriseStr[12];   // e.g. "06:08 AM"
    char sunsetStr[12];    // e.g. "06:24 PM"
    char dayLengthStr[16]; // e.g. "12h 16m"

    // Air Quality
    int aqi;
    char aqiCategory[20];
    float pm25;
    float pm10;
    float co;
    float no2;
    float so2;
    float o3;

    int weatherCode;
    char condition[32];
    char description[64];
    char location[32];

    // Forecasts
    HourlyPoint hourly[HOURLY_HOURS_COUNT];
    DailyPoint daily[DAILY_DAYS_COUNT];
    MetroPoint metros[4];

    // Status
    bool valid;
    bool apiError;
    char lastUpdateStr[16];
    uint32_t lastUpdateMillis;
};

enum WeatherScreen {
    // 1. Forecast Timeline & Visual Graph (Screens 1 - 5)
    SCREEN_CURRENT = 0,     // Screen 1: Current Weather Overview
    SCREEN_HOURLY,          // Screen 2: Hourly Forecast (Hours 1 - 6)
    SCREEN_HOURLY_2,        // Screen 3: Extended Hourly Forecast (Hours 7 - 12)
    SCREEN_CHART,           // Screen 4: 24-Hour Graphical Temperature & Rain Trend
    SCREEN_DAILY,           // Screen 5: 5-Day Extended Forecast

    // 2. Deep Atmospheric & Environmental Health (Screens 6 - 11)
    SCREEN_DETAILS,         // Screen 6: Atmospheric Details & Visibility
    SCREEN_WIND_RADAR,      // Screen 7: Wind & Atmospheric Dynamics
    SCREEN_PRECIP_MOISTURE, // Screen 8: Precipitation & Moisture Radar
    SCREEN_AQI,             // Screen 9: Air Quality Index (AQI)
    SCREEN_UV_SOLAR,        // Screen 10: Solar & UV Radiation Advisory
    SCREEN_SUN,             // Screen 11: Sun & Daylight Environment

    // 3. Astronomy & Living Indices (Screens 12 - 14)
    SCREEN_MOON_ASTRONOMY,  // Screen 12: Lunar Moon Phase & Stargazing Radar
    SCREEN_REGIONAL_METROS, // Screen 13: Regional Metros Weather Radar
    SCREEN_LIVING_INDEX,    // Screen 14: Outdoor & Living Comfort Index

    // 4. India Top Headlines News (Screens 15 - 16, 3 news per page)
    SCREEN_NEWS_1,          // Screen 15: India News — Stories 1, 2, 3
    SCREEN_NEWS_2,          // Screen 16: India News — Stories 4, 5, 6

    // 5. Financial Markets, Commodities & Global World Time (Screens 17 - 20)
    SCREEN_MARKET,          // Screen 17: Indian Stock Market — Top Shares & Indices
    SCREEN_COMMODITIES,     // Screen 18: Gold, Silver, Crude Oil & Forex Radar
    SCREEN_WORLD_CLOCKS,    // Screen 19: Global Financial Capitals (World Time)
    SCREEN_SYSTEM,          // Screen 20: SensorsView System Status & Diagnostics

    SCREEN_COUNT            // Total: 20
};

extern WeatherData weatherData;
