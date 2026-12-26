#pragma once
#include <Arduino.h>

struct StockQuote {
    char symbol[12];   // e.g. "SENSEX", "NIFTY", "RELIANCE"
    char name[20];     // e.g. "BSE Sensex", "Nifty 50"
    float price;       // Current price in INR
    float changePct;   // Change percentage e.g. +1.24% or -0.85%
};

struct CommodityQuote {
    char symbol[16];   // e.g. "GOLD 24K", "SILVER 999", "USD / INR", "BRENT CRUDE"
    char unit[16];     // e.g. "per 10g", "per 1kg", "Forex", "per bbl"
    float price;       // Price in INR or USD
    float changePct;   // % change
    bool isINR;        // true if INR (Rs.), false if USD ($)
};

#define MARKET_STOCKS_COUNT 6
#define COMMODITIES_COUNT   4

struct MarketData {
    StockQuote stocks[MARKET_STOCKS_COUNT];
    CommodityQuote commodities[COMMODITIES_COUNT];
    char lastUpdateStr[16];
    bool valid = false;
};

extern MarketData marketData;
