#pragma once
#include <Arduino.h>

struct NewsArticle {
    char source[32];
    char title[128];
    char description[180];
};

#define NEWS_ARTICLES_COUNT 6

struct NewsData {
    NewsArticle articles[NEWS_ARTICLES_COUNT];
    char lastUpdateStr[16];
    bool valid = false;
    bool apiError = false;
};

extern NewsData newsData;
