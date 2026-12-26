#include "time_manager.h"

TimeManager timeMgr;

void TimeManager::begin(long timezoneOffsetSec, int daylightOffsetSec, const char* server1, const char* server2) {
    Serial.println("[Time] Configuring NTP...");
    configTime(timezoneOffsetSec, daylightOffsetSec, server1, server2);
}

bool TimeManager::isSynchronized() {
    time_t now = time(nullptr);
    // Year > 2020 means time is validly synced
    if (now > 1600000000) {
        _synced = true;
        return true;
    }
    return false;
}

time_t TimeManager::getEpochTime() {
    return time(nullptr);
}

int TimeManager::getHour24() {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);
    if (!timeinfo) return 12;
    return timeinfo->tm_hour;
}

void TimeManager::getTimeString12H(char* buffer, size_t maxLen) {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);
    if (now < 1600000000 || !timeinfo) {
        snprintf(buffer, maxLen, "--:--:-- --");
        return;
    }
    int hour12 = timeinfo->tm_hour % 12;
    if (hour12 == 0) hour12 = 12;
    const char* ampm = (timeinfo->tm_hour >= 12) ? "PM" : "AM";
    snprintf(buffer, maxLen, "%02d:%02d:%02d %s", hour12, timeinfo->tm_min, timeinfo->tm_sec, ampm);
}

void TimeManager::getTimeString24H(char* buffer, size_t maxLen) {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);
    if (now < 1600000000 || !timeinfo) {
        snprintf(buffer, maxLen, "--:--");
        return;
    }
    snprintf(buffer, maxLen, "%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min);
}

void TimeManager::getDateString(char* buffer, size_t maxLen) {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);
    if (now < 1600000000 || !timeinfo) {
        snprintf(buffer, maxLen, "Syncing...");
        return;
    }
    const char* days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    snprintf(buffer, maxLen, "%s, %d %s", days[timeinfo->tm_wday], timeinfo->tm_mday, months[timeinfo->tm_mon]);
}

void TimeManager::getFullDateString(char* buffer, size_t maxLen) {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);
    if (now < 1600000000 || !timeinfo) {
        snprintf(buffer, maxLen, "-- --- ----");
        return;
    }
    const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    snprintf(buffer, maxLen, "%02d %s %04d", timeinfo->tm_mday, months[timeinfo->tm_mon], timeinfo->tm_year + 1900);
}

void TimeManager::getDateDDMMYYYY(char* buffer, size_t maxLen) {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);
    if (now < 1600000000 || !timeinfo) {
        snprintf(buffer, maxLen, "--/--/----");
        return;
    }
    snprintf(buffer, maxLen, "%02d/%02d/%04d", timeinfo->tm_mday, timeinfo->tm_mon + 1, timeinfo->tm_year + 1900);
}

void TimeManager::formatIsoTo12H(const char* isoStr, char* outBuffer, size_t maxLen) {
    // Expected format: "YYYY-MM-DDTHH:MM" e.g. "2026-09-15T06:08"
    if (!isoStr || strlen(isoStr) < 16) {
        snprintf(outBuffer, maxLen, "--:--");
        return;
    }
    const char* tPtr = strchr(isoStr, 'T');
    if (!tPtr) {
        snprintf(outBuffer, maxLen, "--:--");
        return;
    }
    int h = 0, m = 0;
    sscanf(tPtr + 1, "%d:%d", &h, &m);
    int h12 = h % 12;
    if (h12 == 0) h12 = 12;
    const char* ampm = (h >= 12) ? "PM" : "AM";
    snprintf(outBuffer, maxLen, "%02d:%02d %s", h12, m, ampm);
}

void TimeManager::formatIsoToHour(const char* isoStr, char* outBuffer, size_t maxLen) {
    // Extracts "10PM", "11PM", "12AM", "1AM"
    if (!isoStr || strlen(isoStr) < 13) {
        snprintf(outBuffer, maxLen, "--");
        return;
    }
    const char* tPtr = strchr(isoStr, 'T');
    if (!tPtr) {
        snprintf(outBuffer, maxLen, "--");
        return;
    }
    int h = 0;
    sscanf(tPtr + 1, "%d", &h);
    int h12 = h % 12;
    if (h12 == 0) h12 = 12;
    const char* ampm = (h >= 12) ? "PM" : "AM";
    snprintf(outBuffer, maxLen, "%d%s", h12, ampm);
}

void TimeManager::formatIsoToDayName(const char* isoDate, char* outBuffer, size_t maxLen) {
    // Expected "YYYY-MM-DD" e.g. "2026-09-15"
    if (!isoDate || strlen(isoDate) < 10) {
        snprintf(outBuffer, maxLen, "---");
        return;
    }
    int y = 0, m = 0, d = 0;
    sscanf(isoDate, "%d-%d-%d", &y, &m, &d);
    struct tm timeinfo = {0};
    timeinfo.tm_year = y - 1900;
    timeinfo.tm_mon = m - 1;
    timeinfo.tm_mday = d;
    time_t t = mktime(&timeinfo);
    if (t <= 0) {
        snprintf(outBuffer, maxLen, "---");
        return;
    }
    const char* days[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    snprintf(outBuffer, maxLen, "%s", days[timeinfo.tm_wday]);
}

void TimeManager::calculateDayLength(const char* sunriseIso, const char* sunsetIso, char* outBuffer, size_t maxLen) {
    if (!sunriseIso || !sunsetIso) {
        snprintf(outBuffer, maxLen, "--h --m");
        return;
    }
    const char* t1 = strchr(sunriseIso, 'T');
    const char* t2 = strchr(sunsetIso, 'T');
    if (!t1 || !t2) {
        snprintf(outBuffer, maxLen, "--h --m");
        return;
    }
    int h1 = 0, m1 = 0, h2 = 0, m2 = 0;
    sscanf(t1 + 1, "%d:%d", &h1, &m1);
    sscanf(t2 + 1, "%d:%d", &h2, &m2);
    int totalM1 = h1 * 60 + m1;
    int totalM2 = h2 * 60 + m2;
    int diffM = totalM2 - totalM1;
    if (diffM < 0) diffM += 24 * 60;
    int diffH = diffM / 60;
    int remM = diffM % 60;
    snprintf(outBuffer, maxLen, "%dh %02dm", diffH, remM);
}
