#pragma once
#include <Arduino.h>
#include <time.h>

class TimeManager {
public:
    void begin(long timezoneOffsetSec, int daylightOffsetSec, const char* server1, const char* server2);
    bool isSynchronized();
    void getTimeString12H(char* buffer, size_t maxLen); // e.g. "08:25 PM"
    void getTimeString24H(char* buffer, size_t maxLen); // e.g. "20:25"
    void getDateString(char* buffer, size_t maxLen);    // e.g. "Tue, 15 Sep"
    void getFullDateString(char* buffer, size_t maxLen);// e.g. "15 Sep 2026"
    void getDateDDMMYYYY(char* buffer, size_t maxLen);  // e.g. "15/09/2026"
    int getHour24();
    time_t getEpochTime();

    // Helper to format an ISO time string like "2026-09-15T06:08" to "06:08 AM"
    static void formatIsoTo12H(const char* isoStr, char* outBuffer, size_t maxLen);
    // Helper to extract hour string like "10 PM" from ISO "2026-09-15T22:00"
    static void formatIsoToHour(const char* isoStr, char* outBuffer, size_t maxLen);
    // Helper to format ISO date "2026-09-15" to 3-letter day "TUE"
    static void formatIsoToDayName(const char* isoDate, char* outBuffer, size_t maxLen);
    // Calculate difference between sunrise and sunset as "12h 16m"
    static void calculateDayLength(const char* sunriseIso, const char* sunsetIso, char* outBuffer, size_t maxLen);

private:
    bool _synced = false;
};

extern TimeManager timeMgr;
