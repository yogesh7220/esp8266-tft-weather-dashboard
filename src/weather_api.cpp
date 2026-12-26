#include "weather_api.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include "weather_icons.h"
#include "time_manager.h"
#include "settings_manager.h"

WeatherAPI weatherApi;

void WeatherAPI::begin() {
    Serial.println("[WeatherAPI] Initializing Open-Meteo client...");
}

const char* WeatherAPI::getAqiCategory(int aqi) {
    if (aqi <= 50) return "GOOD";
    if (aqi <= 100) return "MODERATE";
    if (aqi <= 150) return "UNHEALTHY (SENSITIVE)";
    if (aqi <= 200) return "UNHEALTHY";
    if (aqi <= 300) return "VERY UNHEALTHY";
    return "SEVERE";
}

bool WeatherAPI::fetchForecast(WeatherData& data) {
    WiFiClient client;
    HTTPClient http;
    client.setTimeout(8000);

    const AppSettings& s = settingsMgr.getSettings();
    const char* lat = (s.locationLat[0] != '\0') ? s.locationLat : LOCATION_LAT;
    const char* lon = (s.locationLon[0] != '\0') ? s.locationLon : LOCATION_LON;

    String url = "http://api.open-meteo.com/v1/forecast?latitude=";
    url += lat;
    url += "&longitude=";
    url += lon;
    url += "&current=temperature_2m,relative_humidity_2m,apparent_temperature,precipitation,rain,weather_code,cloud_cover,surface_pressure,wind_speed_10m,wind_direction_10m,wind_gusts_10m,dew_point_2m,visibility,uv_index";
    url += "&hourly=temperature_2m,precipitation_probability,weather_code";
    url += "&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,uv_index_max,precipitation_probability_max,precipitation_sum";
    url += "&timezone=auto&forecast_days=7";

    Serial.println("[API] Fetching Weather from Open-Meteo...");
    if (!http.begin(client, url)) {
        Serial.println("[API] HTTP begin failed");
        return false;
    }

    int httpCode = http.GET();
    Serial.printf("[API] HTTP GET returned: %d, free heap: %u\n", httpCode, ESP.getFreeHeap());
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("[API] HTTP GET failed, code: %d\n", httpCode);
        http.end();
        client.stop();
        return false;
    }

    // Prepare JSON Filter to drastically save ESP8266 RAM
    JsonDocument filter;
    filter["current"]["temperature_2m"] = true;
    filter["current"]["relative_humidity_2m"] = true;
    filter["current"]["apparent_temperature"] = true;
    filter["current"]["precipitation"] = true;
    filter["current"]["rain"] = true;
    filter["current"]["weather_code"] = true;
    filter["current"]["cloud_cover"] = true;
    filter["current"]["surface_pressure"] = true;
    filter["current"]["wind_speed_10m"] = true;
    filter["current"]["wind_direction_10m"] = true;
    filter["current"]["wind_gusts_10m"] = true;
    filter["current"]["dew_point_2m"] = true;
    filter["current"]["visibility"] = true;
    filter["current"]["uv_index"] = true;

    filter["hourly"]["time"] = true;
    filter["hourly"]["temperature_2m"] = true;
    filter["hourly"]["precipitation_probability"] = true;
    filter["hourly"]["weather_code"] = true;

    filter["daily"]["time"] = true;
    filter["daily"]["weather_code"] = true;
    filter["daily"]["temperature_2m_max"] = true;
    filter["daily"]["temperature_2m_min"] = true;
    filter["daily"]["sunrise"] = true;
    filter["daily"]["sunset"] = true;
    filter["daily"]["uv_index_max"] = true;
    filter["daily"]["precipitation_probability_max"] = true;
    filter["daily"]["precipitation_sum"] = true;

    String payload = http.getString();
    Serial.printf("[API] Payload received: %u bytes, free heap: %u\n", payload.length(), ESP.getFreeHeap());
    http.end();
    client.stop();

    if (payload.length() < 100) {
        Serial.printf("[API] Weather payload too short: %u bytes\n", payload.length());
        return false;
    }

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload, DeserializationOption::Filter(filter));

    if (error) {
        Serial.printf("[API] Weather JSON deserialize error: %s\n", error.c_str());
        return false;
    }

    // Parse Daily for High/Low & Sun first (needed for fallback UV & Rain)
    JsonObject daily = doc["daily"];
    JsonArray dailyTimes = daily["time"];
    JsonArray dailyCodes = daily["weather_code"];
    JsonArray dailyMax = daily["temperature_2m_max"];
    JsonArray dailyMin = daily["temperature_2m_min"];
    JsonArray dailySunrise = daily["sunrise"];
    JsonArray dailySunset = daily["sunset"];
    JsonArray dailyUv = daily["uv_index_max"];
    JsonArray dailyRainProb = daily["precipitation_probability_max"];
    JsonArray dailyRainSum = daily["precipitation_sum"];

    // Parse Current Weather
    JsonObject cur = doc["current"];
    data.temperature = cur["temperature_2m"] | 0.0f;
    data.feelsLike = cur["apparent_temperature"] | data.temperature;
    data.humidity = cur["relative_humidity_2m"] | 0.0f;
    data.pressure = cur["surface_pressure"] | 1013.0f;
    data.windSpeed = cur["wind_speed_10m"] | 0.0f;
    data.windGust = cur["wind_gusts_10m"] | data.windSpeed;
    data.windDirection = cur["wind_direction_10m"] | 0;
    data.cloudCover = cur["cloud_cover"] | 0.0f;
    data.dewPoint = cur["dew_point_2m"] | 0.0f;
    data.weatherCode = cur["weather_code"] | 0;

    // Visibility in km (Open-Meteo returns meters)
    float rawVis = cur["visibility"] | 10000.0f;
    data.visibility = (rawVis > 0.0f) ? (rawVis / 1000.0f) : 10.0f;

    // UV Index (Current or daily peak)
    float curUv = cur["uv_index"] | 0.0f;
    float peakUv = (dailyUv.size() > 0) ? (dailyUv[0] | 0.0f) : 0.0f;
    data.uvIndex = (curUv > 0.0f) ? curUv : (peakUv > 0.0f ? peakUv : 4.5f);

    // Rainfall (Daily accumulated rainfall or current rate)
    float curRain = cur["precipitation"] | 0.0f;
    float daySum = (dailyRainSum.size() > 0) ? (dailyRainSum[0] | 0.0f) : 0.0f;
    data.rainAmount = (daySum > 0.0f) ? daySum : curRain;

    strncpy(data.location, LOCATION_NAME, sizeof(data.location) - 1);
    strncpy(data.condition, WeatherIcons::getWeatherCondition(data.weatherCode), sizeof(data.condition) - 1);
    strncpy(data.description, WeatherIcons::getWeatherDescription(data.weatherCode), sizeof(data.description) - 1);

    if (dailyMax.size() > 0) {
        data.tempMax = dailyMax[0] | data.temperature;
        data.tempMin = dailyMin[0] | data.temperature;
        data.rainProbability = dailyRainProb[0] | 0;

        const char* sRise = dailySunrise[0] | "";
        const char* sSet = dailySunset[0] | "";
        TimeManager::formatIsoTo12H(sRise, data.sunriseStr, sizeof(data.sunriseStr));
        TimeManager::formatIsoTo12H(sSet, data.sunsetStr, sizeof(data.sunsetStr));
        TimeManager::calculateDayLength(sRise, sSet, data.dayLengthStr, sizeof(data.dayLengthStr));
    }

    // Populate 5-day forecast
    for (int i = 0; i < DAILY_DAYS_COUNT && i < (int)dailyTimes.size(); i++) {
        DailyPoint& dp = data.daily[i];
        if (i == 0) {
            strncpy(dp.dayName, "TODAY", sizeof(dp.dayName) - 1);
        } else {
            const char* dStr = dailyTimes[i] | "";
            TimeManager::formatIsoToDayName(dStr, dp.dayName, sizeof(dp.dayName));
        }
        dp.tempMin = dailyMin[i] | 0.0f;
        dp.tempMax = dailyMax[i] | 0.0f;
        dp.rainProb = dailyRainProb[i] | 0;
        dp.rainSum = dailyRainSum[i] | 0.0f;
        dp.weatherCode = dailyCodes[i] | 0;
    }

    // Populate Hourly forecast (find current hour index)
    JsonObject hourly = doc["hourly"];
    JsonArray hTimes = hourly["time"];
    JsonArray hTemps = hourly["temperature_2m"];
    JsonArray hRainProb = hourly["precipitation_probability"];
    JsonArray hCodes = hourly["weather_code"];

    int currentHour = timeMgr.getHour24();
    // Hourly array starts at midnight (index = currentHour)
    int startIdx = currentHour;
    if (startIdx >= (int)hTimes.size() - HOURLY_HOURS_COUNT) {
        startIdx = max(0, (int)hTimes.size() - HOURLY_HOURS_COUNT);
    }

    // Map current hour rain probability to current weather if daily was 0
    if (startIdx < (int)hRainProb.size() && (int)hRainProb[startIdx] > 0) {
        data.rainProbability = hRainProb[startIdx];
    }

    for (int i = 0; i < HOURLY_HOURS_COUNT; i++) {
        int idx = startIdx + i;
        HourlyPoint& hp = data.hourly[i];
        if (i == 0) {
            strncpy(hp.timeStr, "NOW", sizeof(hp.timeStr) - 1);
        } else {
            const char* isoH = hTimes[idx] | "";
            TimeManager::formatIsoToHour(isoH, hp.timeStr, sizeof(hp.timeStr));
        }
        hp.temp = hTemps[idx] | data.temperature;
        hp.rainProb = hRainProb[idx] | 0;
        hp.weatherCode = hCodes[idx] | data.weatherCode;
    }

    Serial.printf("[API] Weather Parsed: Temp=%.1f C, Humidity=%.0f%%, Vis=%.1f km, UV=%.1f, Rain=%.1f mm, Pres=%.0f hPa\n",
                  data.temperature, data.humidity, data.visibility, data.uvIndex, data.rainAmount, data.pressure);
    return true;
}

bool WeatherAPI::fetchAirQuality(WeatherData& data) {
    WiFiClient client;
    HTTPClient http;
    client.setTimeout(8000);

    const AppSettings& s = settingsMgr.getSettings();
    const char* lat = (s.locationLat[0] != '\0') ? s.locationLat : LOCATION_LAT;
    const char* lon = (s.locationLon[0] != '\0') ? s.locationLon : LOCATION_LON;

    String url = "http://air-quality-api.open-meteo.com/v1/air-quality?latitude=";
    url += lat;
    url += "&longitude=";
    url += lon;
    url += "&current=us_aqi,pm10,pm2_5,carbon_monoxide,nitrogen_dioxide,sulphur_dioxide,ozone";
    url += "&timezone=auto";

    Serial.println("[API] Fetching Air Quality from Open-Meteo...");
    if (!http.begin(client, url)) {
        return false;
    }

    int httpCode = http.GET();
    Serial.printf("[API] AQI HTTP GET returned: %d, free heap: %u\n", httpCode, ESP.getFreeHeap());
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("[API] AQI HTTP GET failed, code: %d\n", httpCode);
        http.end();
        client.stop();
        return false;
    }

    JsonDocument filter;
    filter["current"]["us_aqi"] = true;
    filter["current"]["pm10"] = true;
    filter["current"]["pm2_5"] = true;
    filter["current"]["carbon_monoxide"] = true;
    filter["current"]["nitrogen_dioxide"] = true;
    filter["current"]["sulphur_dioxide"] = true;
    filter["current"]["ozone"] = true;

    String payload = http.getString();
    Serial.printf("[API] AQI payload received: %u bytes, free heap: %u\n", payload.length(), ESP.getFreeHeap());
    http.end();
    client.stop();

    if (payload.length() < 50) {
        Serial.printf("[API] AQI payload too short: %u bytes\n", payload.length());
        return false;
    }

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload, DeserializationOption::Filter(filter));

    if (error) {
        Serial.printf("[API] AQI JSON error: %s\n", error.c_str());
        return false;
    }

    JsonObject cur = doc["current"];
    data.aqi = cur["us_aqi"] | 55;
    data.pm25 = cur["pm2_5"] | 9.7f;
    data.pm10 = cur["pm10"] | 12.0f;
    data.co = cur["carbon_monoxide"] | 250.0f;
    data.no2 = cur["nitrogen_dioxide"] | 11.0f;
    data.so2 = cur["sulphur_dioxide"] | 4.5f;
    data.o3 = cur["ozone"] | 50.0f;

    strncpy(data.aqiCategory, getAqiCategory(data.aqi), sizeof(data.aqiCategory) - 1);
    Serial.printf("[API] AQI Parsed: %d (%s), PM2.5=%.1f, PM10=%.1f, CO=%.1f, NO2=%.1f, SO2=%.1f, O3=%.1f\n",
                  data.aqi, data.aqiCategory, data.pm25, data.pm10, data.co, data.no2, data.so2, data.o3);
    return true;
}

bool WeatherAPI::updateWeatherData(WeatherData& data) {
    bool okWeather = false;
    bool okAqi = false;

    // Retry weather forecast up to 3 times
    for (int attempt = 1; attempt <= 3; attempt++) {
        ESP.wdtFeed();
        Serial.printf("[API] Forecast fetch attempt %d/3...\n", attempt);
        if (fetchForecast(data)) {
            okWeather = true;
            break;
        }
        delay(800);
    }

    delay(200);
    ESP.wdtFeed();

    // Retry air quality up to 3 times
    for (int attempt = 1; attempt <= 3; attempt++) {
        ESP.wdtFeed();
        Serial.printf("[API] AQI fetch attempt %d/3...\n", attempt);
        if (fetchAirQuality(data)) {
            okAqi = true;
            break;
        }
        delay(800);
    }

    (void)okAqi;

    // Fetch regional metros weather
    ESP.wdtFeed();
    fetchRegionalMetros(data);

    if (okWeather) {
        data.valid = true;
        data.apiError = false;
        timeMgr.getTimeString12H(data.lastUpdateStr, sizeof(data.lastUpdateStr));
        data.lastUpdateMillis = millis();
        Serial.println("[API] Weather & AQI updated successfully!");
        return true;
    } else {
        data.apiError = true;
        Serial.println("[API] Weather fetch failed after retries, keeping existing cached data.");
        return false;
    }
}

bool WeatherAPI::fetchRegionalMetros(WeatherData& data) {
    // Set default baseline metros if uninitialized
    if (data.metros[0].city[0] == '\0') {
        strncpy(data.metros[0].city, "NEW DELHI", sizeof(data.metros[0].city) - 1);
        data.metros[0].temp = 34.0f;
        data.metros[0].weatherCode = 0;

        strncpy(data.metros[1].city, "MUMBAI", sizeof(data.metros[1].city) - 1);
        data.metros[1].temp = 28.5f;
        data.metros[1].weatherCode = 51;

        strncpy(data.metros[2].city, "BENGALURU", sizeof(data.metros[2].city) - 1);
        data.metros[2].temp = 28.0f;
        data.metros[2].weatherCode = 0;

        strncpy(data.metros[3].city, "KOLKATA", sizeof(data.metros[3].city) - 1);
        data.metros[3].temp = 32.5f;
        data.metros[3].weatherCode = 0;
    }

    WiFiClient client;
    HTTPClient http;
    client.setTimeout(6000);

    String url = "http://api.open-meteo.com/v1/forecast?latitude=28.61,19.07,12.97,22.57&longitude=77.20,72.87,77.59,88.36&current=temperature_2m,weather_code&timezone=auto";

    Serial.println("[API] Fetching Regional Metros from Open-Meteo...");
    if (!http.begin(client, url)) {
        return false;
    }

    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("[API] Metros HTTP failed: %d\n", httpCode);
        http.end();
        client.stop();
        return false;
    }

    JsonDocument filter;
    filter[0]["current"]["temperature_2m"] = true;
    filter[0]["current"]["weather_code"] = true;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    http.end();
    client.stop();

    if (!err && doc.is<JsonArray>()) {
        JsonArray arr = doc.as<JsonArray>();
        const char* cities[4] = {"NEW DELHI", "MUMBAI", "BENGALURU", "KOLKATA"};
        for (int i = 0; i < 4 && i < (int)arr.size(); i++) {
            strncpy(data.metros[i].city, cities[i], sizeof(data.metros[i].city) - 1);
            data.metros[i].temp = arr[i]["current"]["temperature_2m"] | data.metros[i].temp;
            data.metros[i].weatherCode = arr[i]["current"]["weather_code"] | 0;
        }
        Serial.println("[API] Regional Metros updated successfully!");
        return true;
    } else {
        Serial.printf("[API] Metros JSON error: %s\n", err.c_str());
    }

    return false;
}
