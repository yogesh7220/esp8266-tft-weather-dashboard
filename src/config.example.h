#pragma once
#include <Arduino.h>

// =======================================================
// Wi-Fi Configuration
// Copy this file to src/config.h and fill in your values.
// =======================================================
#define WIFI_SSID     "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// =======================================================
// Location Configuration (Default: Gwalior, India)
// =======================================================
#define LOCATION_NAME   "GWALIOR"
#define LOCATION_LAT    "26.2183"
#define LOCATION_LON    "78.1828"

// Timezone offset for India: UTC + 5:30 (19800 seconds)
#define TIMEZONE_OFFSET_SEC  19800
#define DAYLIGHT_OFFSET_SEC  0
#define NTP_SERVER_1         "pool.ntp.org"
#define NTP_SERVER_2         "time.nist.gov"

// =======================================================
// Intervals & Timers (in milliseconds)
// =======================================================
#define SCREEN_ROTATION_TIME     8000UL    // Rotate screens every 8s
#define WEATHER_UPDATE_INTERVAL  600000UL  // Refresh weather every 10 mins
#define NEWS_UPDATE_INTERVAL     900000UL  // Refresh news every 15 mins
#define MARKET_UPDATE_INTERVAL   900000UL  // Refresh stock market every 15 mins
#define API_RETRY_INTERVAL       30000UL   // Retry failed API call after 30s
#define CLOCK_UPDATE_INTERVAL    1000UL    // Clock refresh every 1s

// Display Resolution
#define SCREEN_WIDTH   480
#define SCREEN_HEIGHT  320

// Pin Definitions (for reference)
// SCK/SCLK : GPIO 14 (D5)
// MOSI/SDI : GPIO 13 (D7)
// MISO/SDO : GPIO 12 (D6) - used for touch T_DO
// TFT_CS   : GPIO 15 (D8)
// TFT_DC   : GPIO 5  (D1)
// TFT_RST  : GPIO 4  (D2)
// TOUCH_CS : GPIO 16 (D0)
