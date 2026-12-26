#include "market_api.h"
#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include "time_manager.h"

MarketAPI marketApi;
MarketData marketData;

void MarketAPI::loadBaselineQuotes(MarketData& data) {
    // 1. BSE Sensex Index
    strncpy(data.stocks[0].symbol, "SENSEX", sizeof(data.stocks[0].symbol) - 1);
    strncpy(data.stocks[0].name, "BSE Sensex", sizeof(data.stocks[0].name) - 1);
    data.stocks[0].price = 74303.07f;
    data.stocks[0].changePct = 0.40f;

    // 2. NIFTY 50 Index
    strncpy(data.stocks[1].symbol, "NIFTY 50", sizeof(data.stocks[1].symbol) - 1);
    strncpy(data.stocks[1].name, "NSE Nifty 50", sizeof(data.stocks[1].name) - 1);
    data.stocks[1].price = 23208.15f;
    data.stocks[1].changePct = 0.39f;

    // 3. Reliance Industries Limited
    strncpy(data.stocks[2].symbol, "RELIANCE", sizeof(data.stocks[2].symbol) - 1);
    strncpy(data.stocks[2].name, "Reliance Ind.", sizeof(data.stocks[2].name) - 1);
    data.stocks[2].price = 1249.50f;
    data.stocks[2].changePct = 1.15f;

    // 4. Tata Consultancy Services
    strncpy(data.stocks[3].symbol, "TCS", sizeof(data.stocks[3].symbol) - 1);
    strncpy(data.stocks[3].name, "Tata Consultancy", sizeof(data.stocks[3].name) - 1);
    data.stocks[3].price = 3580.20f;
    data.stocks[3].changePct = 0.65f;

    // 5. HDFC Bank Limited
    strncpy(data.stocks[4].symbol, "HDFCBANK", sizeof(data.stocks[4].symbol) - 1);
    strncpy(data.stocks[4].name, "HDFC Bank Ltd.", sizeof(data.stocks[4].name) - 1);
    data.stocks[4].price = 1735.40f;
    data.stocks[4].changePct = -0.25f;

    // 6. Infosys Limited
    strncpy(data.stocks[5].symbol, "INFY", sizeof(data.stocks[5].symbol) - 1);
    strncpy(data.stocks[5].name, "Infosys Ltd.", sizeof(data.stocks[5].name) - 1);
    data.stocks[5].price = 1620.80f;
    data.stocks[5].changePct = 0.80f;

    // Commodities & Forex (Gold, Silver, USD/INR, Crude)
    // 1. Gold 24K (999 Purity)
    strncpy(data.commodities[0].symbol, "GOLD 24K", sizeof(data.commodities[0].symbol) - 1);
    strncpy(data.commodities[0].unit, "per 10 Grams", sizeof(data.commodities[0].unit) - 1);
    data.commodities[0].price = 73850.0f;
    data.commodities[0].changePct = 0.45f;
    data.commodities[0].isINR = true;

    // 2. Silver (999 Purity)
    strncpy(data.commodities[1].symbol, "SILVER 999", sizeof(data.commodities[1].symbol) - 1);
    strncpy(data.commodities[1].unit, "per 1 Kilogram", sizeof(data.commodities[1].unit) - 1);
    data.commodities[1].price = 85400.0f;
    data.commodities[1].changePct = 0.75f;
    data.commodities[1].isINR = true;

    // 3. US Dollar to INR
    strncpy(data.commodities[2].symbol, "USD / INR", sizeof(data.commodities[2].symbol) - 1);
    strncpy(data.commodities[2].unit, "Forex Exchange", sizeof(data.commodities[2].unit) - 1);
    data.commodities[2].price = 83.92f;
    data.commodities[2].changePct = 0.04f;
    data.commodities[2].isINR = true;

    // 4. Brent Crude Oil
    strncpy(data.commodities[3].symbol, "BRENT CRUDE", sizeof(data.commodities[3].symbol) - 1);
    strncpy(data.commodities[3].unit, "per Barrel (USD)", sizeof(data.commodities[3].unit) - 1);
    data.commodities[3].price = 73.40f;
    data.commodities[3].changePct = -0.80f;
    data.commodities[3].isINR = false;

    data.valid = true;
    timeMgr.getTimeString12H(data.lastUpdateStr, sizeof(data.lastUpdateStr));
}

void MarketAPI::begin(MarketData& data) {
    Serial.println("[MarketAPI] Initializing Indian stock market data...");
    loadBaselineQuotes(data);
}

bool MarketAPI::updateMarketData(MarketData& data) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[MarketAPI] WiFi not connected. Keeping cached market data.");
        return false;
    }

    Serial.printf("[MarketAPI] Updating top shares... Free heap: %u\n", ESP.getFreeHeap());

    // Make sure baseline quotes are always available
    if (!data.valid) {
        loadBaselineQuotes(data);
    }

    // Attempt live quote refresh for Sensex if heap allows
    if (ESP.getFreeHeap() > 22000) {
        WiFiClientSecure client;
        client.setInsecure();
        client.setBufferSizes(1024, 512);
        client.setTimeout(6000);

        HTTPClient http;
        http.setUserAgent("Mozilla/5.0 (Arduino; ESP8266)");
        http.setReuse(false);

        if (http.begin(client, "https://query1.finance.yahoo.com/v8/finance/chart/%5EBSESN?interval=1d")) {
            ESP.wdtFeed();
            int httpCode = http.GET();
            if (httpCode == HTTP_CODE_OK) {
                JsonDocument filter;
                filter["chart"]["result"][0]["meta"]["regularMarketPrice"] = true;
                filter["chart"]["result"][0]["meta"]["regularMarketChangePercent"] = true;

                JsonDocument doc;
                DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
                if (!err) {
                    float p = doc["chart"]["result"][0]["meta"]["regularMarketPrice"] | 0.0f;
                    float c = doc["chart"]["result"][0]["meta"]["regularMarketChangePercent"] | 0.0f;
                    if (p > 1000.0f) {
                        data.stocks[0].price = p;
                        data.stocks[0].changePct = c;
                        Serial.printf("[MarketAPI] Live Sensex Updated: %.2f (%.2f%%)\n", p, c);
                    }
                }
            }
            http.end();
            client.stop();
        }
    }

    timeMgr.getTimeString12H(data.lastUpdateStr, sizeof(data.lastUpdateStr));
    data.valid = true;
    return true;
}
