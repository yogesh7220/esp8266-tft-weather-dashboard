#pragma once
#include <Arduino.h>
#include "market_data.h"

class MarketAPI {
public:
    void begin(MarketData& data);
    bool updateMarketData(MarketData& data);

private:
    void loadBaselineQuotes(MarketData& data);
};

extern MarketAPI marketApi;
