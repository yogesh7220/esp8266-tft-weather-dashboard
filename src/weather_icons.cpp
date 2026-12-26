#include "weather_icons.h"
#include "theme.h"

const char* WeatherIcons::getWeatherCondition(int wmoCode) {
    switch (wmoCode) {
        case 0: return "Clear Sky";
        case 1: return "Mainly Clear";
        case 2: return "Partly Cloudy";
        case 3: return "Overcast";
        case 45:
        case 48: return "Foggy";
        case 51:
        case 53:
        case 55: return "Drizzle";
        case 56:
        case 57: return "Freezing Drizzle";
        case 61: return "Light Rain";
        case 63: return "Moderate Rain";
        case 65: return "Heavy Rain";
        case 66:
        case 67: return "Freezing Rain";
        case 71:
        case 73:
        case 75: return "Snowfall";
        case 77: return "Snow Grains";
        case 80:
        case 81:
        case 82: return "Rain Showers";
        case 85:
        case 86: return "Snow Showers";
        case 95: return "Thunderstorm";
        case 96:
        case 99: return "Thunderstorm Hail";
        default: return "Partly Cloudy";
    }
}

const char* WeatherIcons::getWeatherDescription(int wmoCode) {
    switch (wmoCode) {
        case 0: return "Clear and sunny sky";
        case 1: return "Mainly sunny with scattered clouds";
        case 2: return "Partly cloudy skies";
        case 3: return "Overcast cloudy skies";
        case 45: return "Fog with low visibility";
        case 48: return "Depositing rime fog";
        case 51: return "Light drizzle expected";
        case 53: return "Moderate drizzle expected";
        case 55: return "Dense drizzle expected";
        case 61: return "Slight rain showers";
        case 63: return "Moderate rain throughout";
        case 65: return "Heavy rain warning";
        case 71: return "Light snowfall";
        case 73: return "Moderate snowfall";
        case 75: return "Heavy snowfall expected";
        case 80: return "Scattered rain showers";
        case 81: return "Moderate rain showers";
        case 82: return "Violent rain showers";
        case 95: return "Thunderstorm with lightning";
        case 96:
        case 99: return "Severe thunderstorm with hail";
        default: return "Pleasant weather conditions";
    }
}

void WeatherIcons::drawSun(TFT_eSPI& tft, int cx, int cy, int r) {
    tft.fillCircle(cx, cy, r, TFT_GOLD);
    // Draw 8 rays
    int rayInner = r + 3;
    int rayOuter = r + 7;
    tft.drawLine(cx, cy - rayInner, cx, cy - rayOuter, TFT_ORANGE);
    tft.drawLine(cx, cy + rayInner, cx, cy + rayOuter, TFT_ORANGE);
    tft.drawLine(cx - rayInner, cy, cx - rayOuter, cy, TFT_ORANGE);
    tft.drawLine(cx + rayInner, cy, cx + rayOuter, cy, TFT_ORANGE);

    int dIn = (rayInner * 707) / 1000;
    int dOut = (rayOuter * 707) / 1000;
    tft.drawLine(cx + dIn, cy - dIn, cx + dOut, cy - dOut, TFT_ORANGE);
    tft.drawLine(cx - dIn, cy - dIn, cx - dOut, cy - dOut, TFT_ORANGE);
    tft.drawLine(cx + dIn, cy + dIn, cx + dOut, cy + dOut, TFT_ORANGE);
    tft.drawLine(cx - dIn, cy + dIn, cx - dOut, cy + dOut, TFT_ORANGE);
}

void WeatherIcons::drawMoon(TFT_eSPI& tft, int cx, int cy, int r) {
    tft.fillCircle(cx, cy, r, TFT_GOLD);
    tft.fillCircle(cx + (r / 2), cy - (r / 4), r - 1, COLOR_BG);
}

void WeatherIcons::drawCloud(TFT_eSPI& tft, int cx, int cy, int scale, uint16_t color) {
    // Fluffy cloud with subtle border outline for high contrast on light backgrounds
    int r1 = 8 * scale;
    int r2 = 12 * scale;
    int r3 = 7 * scale;

    // Outline
    tft.fillCircle(cx - 10 * scale, cy + 2 * scale, r1 + 1, COLOR_BORDER);
    tft.fillCircle(cx, cy - 3 * scale, r2 + 1, COLOR_BORDER);
    tft.fillCircle(cx + 10 * scale, cy + 2 * scale, r3 + 1, COLOR_BORDER);
    tft.fillRoundRect(cx - 16 * scale, cy + 2 * scale, 32 * scale, 10 * scale, 4 * scale, COLOR_BORDER);

    // Fill
    tft.fillCircle(cx - 10 * scale, cy + 2 * scale, r1, color);
    tft.fillCircle(cx, cy - 3 * scale, r2, color);
    tft.fillCircle(cx + 10 * scale, cy + 2 * scale, r3, color);
    tft.fillRoundRect(cx - 16 * scale, cy + 2 * scale, 32 * scale, 10 * scale, 4 * scale, color);
}

void WeatherIcons::drawRain(TFT_eSPI& tft, int cx, int cy, int scale, bool heavy) {
    int startY = cy + 12 * scale;
    int len = (heavy ? 8 : 5) * scale;
    uint16_t c = COLOR_BLUE;

    tft.drawLine(cx - 10 * scale, startY, cx - 13 * scale, startY + len, c);
    tft.drawLine(cx - 2 * scale, startY + 2 * scale, cx - 5 * scale, startY + len + 2 * scale, c);
    tft.drawLine(cx + 6 * scale, startY, cx + 3 * scale, startY + len, c);
    if (heavy) {
        tft.drawLine(cx + 12 * scale, startY + 2 * scale, cx + 9 * scale, startY + len + 2 * scale, c);
    }
}

void WeatherIcons::drawLightning(TFT_eSPI& tft, int cx, int cy, int scale) {
    int lx = cx;
    int ly = cy + 10 * scale;
    tft.fillTriangle(lx, ly, lx - 4 * scale, ly + 8 * scale, lx + 2 * scale, ly + 8 * scale, TFT_YELLOW);
    tft.fillTriangle(lx + 1 * scale, ly + 8 * scale, lx - 2 * scale, ly + 16 * scale, lx + 4 * scale, ly + 8 * scale, TFT_YELLOW);
}

void WeatherIcons::drawSnow(TFT_eSPI& tft, int cx, int cy, int scale) {
    int startY = cy + 12 * scale;
    tft.fillCircle(cx - 8 * scale, startY + 3 * scale, 2 * scale, TFT_WHITE);
    tft.fillCircle(cx, startY + 6 * scale, 2 * scale, TFT_WHITE);
    tft.fillCircle(cx + 8 * scale, startY + 3 * scale, 2 * scale, TFT_WHITE);
}

void WeatherIcons::drawFog(TFT_eSPI& tft, int cx, int cy, int scale) {
    int w = 32 * scale;
    int y0 = cy - 4 * scale;
    tft.fillRect(cx - w / 2, y0, w, 2 * scale, TFT_LIGHTGREY);
    tft.fillRect(cx - (w * 3) / 8, y0 + 5 * scale, (w * 3) / 4, 2 * scale, TFT_LIGHTGREY);
    tft.fillRect(cx - (w * 7) / 16, y0 + 10 * scale, (w * 7) / 8, 2 * scale, TFT_LIGHTGREY);
}

void WeatherIcons::drawWeatherIcon(TFT_eSPI& tft, int x, int y, int wmoCode, bool isNight, int size) {
    // size 1: small (~36x36), size 2: medium (~50x50), size 3: large (~70x70)
    int scale = size;

    switch (wmoCode) {
        case 0: // Clear sky
            if (isNight) {
                drawMoon(tft, x, y, 12 * scale);
            } else {
                drawSun(tft, x, y, 11 * scale);
            }
            break;

        case 1:
        case 2: // Partly cloudy
            if (isNight) {
                drawMoon(tft, x + 6 * scale, y - 6 * scale, 8 * scale);
            } else {
                drawSun(tft, x + 6 * scale, y - 6 * scale, 8 * scale);
            }
            drawCloud(tft, x - 2 * scale, y + 2 * scale, scale, TFT_WHITE);
            break;

        case 3: // Overcast
            drawCloud(tft, x + 6 * scale, y - 4 * scale, scale, TFT_DARKGREY);
            drawCloud(tft, x - 4 * scale, y + 2 * scale, scale, TFT_WHITE);
            break;

        case 45:
        case 48: // Fog
            drawFog(tft, x, y, scale);
            break;

        case 51:
        case 53:
        case 55:
        case 80: // Light rain / drizzle
            drawCloud(tft, x, y - 4 * scale, scale, TFT_WHITE);
            drawRain(tft, x, y, scale, false);
            break;

        case 61:
        case 63:
        case 65:
        case 81:
        case 82: // Rain / Heavy rain
            drawCloud(tft, x, y - 4 * scale, scale, TFT_SILVER);
            drawRain(tft, x, y, scale, true);
            break;

        case 71:
        case 73:
        case 75:
        case 77:
        case 85:
        case 86: // Snow
            drawCloud(tft, x, y - 4 * scale, scale, TFT_LIGHTGREY);
            drawSnow(tft, x, y, scale);
            break;

        case 95:
        case 96:
        case 99: // Thunderstorm
            drawCloud(tft, x, y - 5 * scale, scale, TFT_DARKGREY);
            drawLightning(tft, x, y, scale);
            drawRain(tft, x, y, scale, false);
            break;

        default:
            drawSun(tft, x + 6 * scale, y - 6 * scale, 8 * scale);
            drawCloud(tft, x - 2 * scale, y + 2 * scale, scale, TFT_WHITE);
            break;
    }
}

void WeatherIcons::drawWiFiIcon(TFT_eSPI& tft, int x, int y, int signalBars) {
    // 4 vertical signal bars with rounded corners
    for (int i = 0; i < 4; i++) {
        int barH = 4 + i * 4;
        int barX = x + i * 5;
        int barY = y + (16 - barH);
        uint16_t color = (i < signalBars) ? COLOR_GREEN : COLOR_BORDER;
        tft.fillRect(barX, barY, 3, barH, color);
    }
}

void WeatherIcons::drawDropIcon(TFT_eSPI& tft, int x, int y, uint16_t color) {
    tft.fillTriangle(x + 4, y, x, y + 7, x + 8, y + 7, color);
    tft.fillCircle(x + 4, y + 7, 4, color);
}

void WeatherIcons::drawWindIcon(TFT_eSPI& tft, int x, int y, uint16_t color) {
    tft.drawFastHLine(x, y, 12, color);
    tft.drawCircle(x + 12, y - 2, 2, color);

    tft.drawFastHLine(x + 2, y + 4, 14, color);
    tft.drawCircle(x + 16, y + 2, 2, color);

    tft.drawFastHLine(x, y + 8, 8, color);
}

void WeatherIcons::drawThermometerIcon(TFT_eSPI& tft, int x, int y, uint16_t color) {
    tft.fillRect(x + 2, y, 3, 10, COLOR_CARD);
    tft.drawRect(x + 1, y - 1, 5, 12, COLOR_BORDER);
    tft.fillCircle(x + 3, y + 11, 4, color);
    tft.fillRect(x + 2, y + 4, 3, 7, color);
}

void WeatherIcons::drawSunriseIcon(TFT_eSPI& tft, int x, int y) {
    tft.fillCircle(x + 10, y + 10, 7, TFT_GOLD);
    tft.fillRect(x, y + 10, 20, 10, COLOR_CARD);
    tft.drawFastHLine(x, y + 10, 20, TFT_ORANGE);
    // Up arrow
    tft.fillTriangle(x + 10, y, x + 6, y + 4, x + 14, y + 4, COLOR_ORANGE);
}

void WeatherIcons::drawSunsetIcon(TFT_eSPI& tft, int x, int y) {
    tft.fillCircle(x + 10, y + 10, 7, TFT_ORANGE);
    tft.fillRect(x, y + 10, 20, 10, COLOR_CARD);
    tft.drawFastHLine(x, y + 10, 20, COLOR_RED);
    // Down arrow
    tft.fillTriangle(x + 10, y + 6, x + 6, y + 2, x + 14, y + 2, TFT_ORANGE);
}

void WeatherIcons::drawAqiBadge(TFT_eSPI& tft, int x, int y, int w, int h, int aqi, const char* category) {
    uint16_t bgCol = COLOR_GREEN;
    if (aqi > 50 && aqi <= 100) bgCol = TFT_YELLOW;
    else if (aqi > 100 && aqi <= 150) bgCol = COLOR_ORANGE;
    else if (aqi > 150 && aqi <= 200) bgCol = COLOR_RED;
    else if (aqi > 200 && aqi <= 300) bgCol = COLOR_PURPLE;
    else if (aqi > 300) bgCol = TFT_MAROON;

    tft.fillRoundRect(x, y, w, h, 6, bgCol);
    tft.drawRoundRect(x, y, w, h, 6, COLOR_BORDER);
    tft.setTextColor((bgCol == TFT_YELLOW) ? COLOR_TEXT : TFT_WHITE, bgCol);
    tft.setTextDatum(MC_DATUM);
    tft.setTextSize(2);
    tft.drawString(category, x + w / 2, y + h / 2);
}
