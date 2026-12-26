#pragma once
#include <Arduino.h>
#include "news_data.h"

class NewsAPI {
public:
    void begin(NewsData& data);
    bool updateNewsData(NewsData& data);

private:
    void loadBaselineArticles(NewsData& data);
};

extern NewsAPI newsApi;
