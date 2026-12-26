#pragma once
#include <Arduino.h>
#include "weather_data.h"
#include "config.h"

class WeatherAPI {
public:
    void begin();
    bool updateWeatherData(WeatherData& data);

private:
    bool fetchForecast(WeatherData& data);
    bool fetchAirQuality(WeatherData& data);
    bool fetchRegionalMetros(WeatherData& data);
    const char* getAqiCategory(int aqi);
};

extern WeatherAPI weatherApi;
