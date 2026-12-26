# ESP8266 TFT Live Dashboard (`SensorsView`)

A PlatformIO / Arduino firmware project for an **ESP8266 (NodeMCU v2)** driving an **ILI9488 320×480 SPI TFT display** with a rotating live information dashboard and built-in web control portal.

## Features

- **Multi-screen TFT UI** (`src/weather_ui.cpp`, `src/weather_icons.cpp`, `src/theme.h`) with automatic screen rotation
- **Weather client** (`src/weather_api.cpp`, `src/weather_data.h`)
- **News feed client** (`src/news_api.cpp`, `src/news_data.h`)
- **Market ticker client** (`src/market_api.cpp`, `src/market_data.h`)
- **NTP time synchronization** (`src/time_manager.cpp`)
- **Persistent settings manager** (`src/settings_manager.cpp`)
- **Built-in HTTP web portal** (`src/web_portal.cpp`) for live telemetry, settings, and control
- **Wi-Fi connection manager** (`src/wifi_manager.cpp`)

## Hardware & Pinout

- **MCU:** ESP8266 (`nodemcuv2`, 160 MHz)
- **Display:** ILI9488 SPI TFT (320×480, rotated to 480×320 landscape)

| Signal | ESP8266 GPIO | NodeMCU Pin |
| --- | --- | --- |
| `SCK / SCLK` | GPIO 14 | D5 |
| `MOSI / SDI` | GPIO 13 | D7 |
| `MISO / SDO` | GPIO 12 | D6 (touch `T_DO`) |
| `TFT_CS` | GPIO 15 | D8 |
| `TFT_DC` | GPIO 5 | D1 |
| `TFT_RST` | GPIO 4 | D2 |
| `TOUCH_CS` | GPIO 16 | D0 |

## Dependencies

Managed automatically via PlatformIO (`platformio.ini`):

- [`bodmer/TFT_eSPI`](https://github.com/Bodmer/TFT_eSPI) `^2.5.43`
- [`bblanchon/ArduinoJson`](https://github.com/bblanchon/ArduinoJson) `^7.0.4`

## Getting Started

1. Clone this repository:
   ```bash
   git clone https://github.com/yogesh7220/esp8266-tft-weather-dashboard.git
   cd esp8266-tft-weather-dashboard
   ```
2. Copy the example configuration and add your own Wi-Fi credentials and location:
   ```bash
   cp src/config.example.h src/config.h
   ```
   Edit `src/config.h`:
   - `WIFI_SSID` / `WIFI_PASSWORD`
   - `LOCATION_NAME`, `LOCATION_LAT`, `LOCATION_LON`
   - `TIMEZONE_OFFSET_SEC` / `DAYLIGHT_OFFSET_SEC`
   *(Note: `src/config.h` is gitignored so your credentials are never committed.)*
3. Build and upload with PlatformIO:
   ```bash
   pio run
   pio run --target upload
   pio device monitor
   ```
   Adjust `upload_port` / `monitor_port` in `platformio.ini` to match your serial port (default: `COM9`).

## License

Released under the [MIT License](LICENSE).
