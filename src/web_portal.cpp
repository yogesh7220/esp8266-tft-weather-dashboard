#include "web_portal.h"
#include "wifi_manager.h"
#include "time_manager.h"
#include "news_data.h"
#include "market_data.h"

WebPortal webPortal;

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>SensorsView Terminal - Settings & Control</title>
<style>
:root {
  --bg: #0b1120;
  --card: #151f33;
  --card-hl: #1d2b45;
  --border: #293a58;
  --text: #f1f5f9;
  --muted: #94a3b8;
  --accent: #38bdf8;
  --accent-glow: rgba(56, 189, 248, 0.15);
  --green: #22c55e;
  --orange: #f97316;
  --red: #ef4444;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
body {
  font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
  background-color: var(--bg);
  color: var(--text);
  line-height: 1.5;
  padding: 16px;
  max-width: 960px;
  margin: 0 auto;
}
header {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
  padding-bottom: 20px;
  border-bottom: 1px solid var(--border);
  margin-bottom: 20px;
}
.brand { display: flex; align-items: center; gap: 12px; }
.logo {
  width: 40px; height: 40px; border-radius: 10px;
  background: linear-gradient(135deg, #0284c7, #38bdf8);
  display: flex; align-items: center; justify-content: center;
  font-weight: 800; font-size: 20px; color: #fff;
  box-shadow: 0 4px 12px rgba(2, 132, 199, 0.4);
}
h1 { font-size: 20px; font-weight: 700; }
.subtitle { font-size: 13px; color: var(--muted); }
.status-badge {
  display: inline-flex; align-items: center; gap: 8px;
  background: var(--card); border: 1px solid var(--border);
  padding: 6px 14px; border-radius: 20px; font-size: 13px;
}
.pulse-dot {
  width: 8px; height: 8px; border-radius: 50%; background: var(--green);
  box-shadow: 0 0 8px var(--green);
  animation: pulse 2s infinite;
}
@keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: 0.4; } }

.grid { display: grid; grid-template-columns: 1fr; gap: 20px; }
@media (min-width: 768px) {
  .grid-2 { grid-template-columns: 1fr 1fr; }
}

.card {
  background: var(--card);
  border: 1px solid var(--border);
  border-radius: 12px;
  padding: 20px;
  box-shadow: 0 4px 20px rgba(0,0,0,0.25);
}
.card-title {
  font-size: 16px; font-weight: 700; color: var(--accent);
  margin-bottom: 14px; display: flex; align-items: center; justify-content: space-between;
}

/* Remote Control Bar */
.control-bar {
  display: flex; flex-wrap: wrap; gap: 10px; align-items: center;
}
button, .btn {
  background: var(--card-hl);
  color: var(--text);
  border: 1px solid var(--border);
  border-radius: 8px;
  padding: 8px 14px;
  font-size: 13px;
  font-weight: 600;
  cursor: pointer;
  transition: all 0.2s;
  display: inline-flex; align-items: center; gap: 6px;
}
button:hover, .btn:hover {
  background: var(--accent);
  color: #0b1120;
  border-color: var(--accent);
  box-shadow: 0 2px 10px var(--accent-glow);
}
button.btn-primary {
  background: #0284c7; border-color: #38bdf8; color: #fff;
}
button.btn-danger {
  background: rgba(239, 68, 68, 0.2); border-color: var(--red); color: #fca5a5;
}
button.btn-danger:hover {
  background: var(--red); color: #fff;
}

/* Form Styles */
.form-group { margin-bottom: 16px; }
label { display: block; font-size: 13px; font-weight: 600; color: var(--muted); margin-bottom: 6px; }
input[type="text"], input[type="number"], select {
  width: 100%;
  background: var(--bg);
  border: 1px solid var(--border);
  border-radius: 8px;
  padding: 10px 12px;
  color: var(--text);
  font-size: 14px;
  outline: none;
  transition: border-color 0.2s;
}
input:focus, select:focus {
  border-color: var(--accent);
  box-shadow: 0 0 0 2px var(--accent-glow);
}

/* Screen Checklist */
.screen-group { margin-bottom: 16px; }
.screen-group-title {
  font-size: 12px; text-transform: uppercase; letter-spacing: 0.05em;
  color: var(--orange); font-weight: 700; margin-bottom: 8px;
  border-bottom: 1px dashed var(--border); padding-bottom: 4px;
}
.screen-grid {
  display: grid; grid-template-columns: repeat(auto-fill, minmax(200px, 1fr)); gap: 8px;
}
.screen-item {
  display: flex; align-items: center; gap: 10px;
  background: var(--card-hl); padding: 8px 12px; border-radius: 6px;
  border: 1px solid transparent; cursor: pointer; transition: all 0.15s;
}
.screen-item:hover { border-color: var(--accent); }
.screen-item input[type="checkbox"] {
  width: 16px; height: 16px; accent-color: var(--accent); cursor: pointer;
}
.screen-item span { font-size: 13px; }

/* Telemetry Stats */
.stat-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(130px, 1fr)); gap: 10px; }
.stat-box {
  background: var(--bg); border: 1px solid var(--border);
  border-radius: 8px; padding: 10px 12px;
}
.stat-label { font-size: 11px; color: var(--muted); text-transform: uppercase; }
.stat-val { font-size: 16px; font-weight: 700; color: var(--text); margin-top: 4px; }

/* Sticky Save Footer */
.save-bar {
  position: sticky; bottom: 16px; margin-top: 24px;
  background: rgba(21, 31, 51, 0.92);
  backdrop-filter: blur(10px);
  border: 1px solid var(--accent);
  border-radius: 12px;
  padding: 14px 20px;
  display: flex; align-items: center; justify-content: space-between;
  box-shadow: 0 8px 30px rgba(0,0,0,0.5);
  z-index: 100;
}
.toast {
  position: fixed; top: 20px; right: 20px;
  background: var(--green); color: #0b1120; font-weight: 700;
  padding: 12px 20px; border-radius: 8px; box-shadow: 0 6px 20px rgba(0,0,0,0.4);
  transform: translateY(-50px); opacity: 0; transition: all 0.3s ease;
  z-index: 999;
}
.toast.show { transform: translateY(0); opacity: 1; }
</style>
</head>
<body>

<header>
  <div class="brand">
    <div class="logo">SV</div>
    <div>
      <h1>SensorsView Terminal</h1>
      <div class="subtitle">3.5" ILI9488 TFT Web Control & Configuration</div>
    </div>
  </div>
  <div class="status-badge">
    <div class="pulse-dot"></div>
    <span id="badgeIp">Connecting...</span>
  </div>
</header>

<div class="toast" id="toast">Settings Saved!</div>

<div class="grid">
  <!-- Card: Live Remote Control -->
  <div class="card">
    <div class="card-title">
      <span>Interactive Remote Control</span>
      <span style="font-size:12px;color:var(--muted)">Instant Display Execution</span>
    </div>
    <div class="control-bar">
      <button type="button" onclick="sendControl('prev')">&#9664; Prev Screen</button>
      <button type="button" onclick="sendControl('next')">Next Screen &#9654;</button>
      <select id="jumpScreenSelect" style="width: auto; padding: 6px 10px;" onchange="jumpToScreen(this.value)">
        <option value="">Jump to Screen...</option>
      </select>
      <button type="button" onclick="sendControl('refresh_weather')">&#127780; Refresh Weather</button>
      <button type="button" onclick="sendControl('refresh_news')">&#128240; Refresh News</button>
      <button type="button" onclick="sendControl('refresh_market')">&#128200; Refresh Market</button>
      <button type="button" class="btn-danger" onclick="if(confirm('Reboot ESP8266 display terminal?')) sendControl('reboot')">&#10227; Reboot</button>
    </div>
  </div>

  <form id="settingsForm" onsubmit="saveSettings(event)">
    <div class="grid grid-2">
      <!-- Card: Rotation & Timers -->
      <div class="card">
        <div class="card-title">Scrolling Timings & Automation</div>
        
        <div class="form-group">
          <label style="display:flex;align-items:center;gap:10px;cursor:pointer;">
            <input type="checkbox" id="autoScroll" name="autoScroll" value="1" style="width:18px;height:18px;accent-color:var(--accent);">
            <span>Enable Automatic Screen Rotation</span>
          </label>
        </div>

        <div class="form-group">
          <label for="scrollDuration">Screen Dwell Time (Seconds per screen)</label>
          <input type="number" id="scrollDuration" name="scrollDuration" min="3" max="120" required>
        </div>

        <div class="form-group">
          <label for="weatherInterval">Weather Refresh Frequency (Minutes)</label>
          <input type="number" id="weatherInterval" name="weatherInterval" min="3" max="180" required>
        </div>

        <div class="form-group">
          <label for="newsInterval">India News Refresh Frequency (Minutes)</label>
          <input type="number" id="newsInterval" name="newsInterval" min="5" max="180" required>
        </div>

        <div class="form-group">
          <label for="marketInterval">Stocks & Commodities Frequency (Minutes)</label>
          <input type="number" id="marketInterval" name="marketInterval" min="5" max="180" required>
        </div>
      </div>

      <!-- Card: Location & Environment -->
      <div class="card">
        <div class="card-title">Weather Location Settings</div>
        
        <div class="form-group">
          <label for="locationName">Display City / Region Name</label>
          <input type="text" id="locationName" name="locationName" maxlength="20" required>
        </div>

        <div class="form-group">
          <label for="locationLat">Latitude (Decimal Degrees)</label>
          <input type="text" id="locationLat" name="locationLat" maxlength="15" required>
        </div>

        <div class="form-group">
          <label for="locationLon">Longitude (Decimal Degrees)</label>
          <input type="text" id="locationLon" name="locationLon" maxlength="15" required>
        </div>

        <div style="background:var(--bg);padding:12px;border-radius:8px;border:1px solid var(--border);margin-top:12px;">
          <div style="font-size:12px;color:var(--muted);">Preset Quick Pick:</div>
          <div style="display:flex;gap:6px;margin-top:6px;flex-wrap:wrap;">
            <button type="button" style="padding:4px 8px;font-size:11px;" onclick="setLoc('GWALIOR','26.2183','78.1828')">Gwalior</button>
            <button type="button" style="padding:4px 8px;font-size:11px;" onclick="setLoc('NEW DELHI','28.6139','77.2090')">New Delhi</button>
            <button type="button" style="padding:4px 8px;font-size:11px;" onclick="setLoc('MUMBAI','19.0760','72.8777')">Mumbai</button>
            <button type="button" style="padding:4px 8px;font-size:11px;" onclick="setLoc('BENGALURU','12.9716','77.5946')">Bengaluru</button>
            <button type="button" style="padding:4px 8px;font-size:11px;" onclick="setLoc('KOLKATA','22.5726','88.3639')">Kolkata</button>
          </div>
        </div>
      </div>
    </div>

    <!-- Card: Screen Selection Checkboxes -->
    <div class="card" style="margin-top: 20px;">
      <div class="card-title">
        <span>Active Screen Selection (20 Total Screens)</span>
        <div style="display:flex;gap:8px;">
          <button type="button" style="padding:4px 10px;font-size:12px;" onclick="toggleAllScreens(true)">Select All</button>
          <button type="button" style="padding:4px 10px;font-size:12px;" onclick="toggleAllScreens(false)">Clear All</button>
        </div>
      </div>

      <div id="screensContainer"></div>
    </div>

    <!-- Sticky Save Bar -->
    <div class="save-bar">
      <div>
        <div style="font-weight:700;font-size:15px;">Hardware Flash Commit</div>
        <div style="font-size:12px;color:var(--muted);">Settings will immediately update and persist across reboots.</div>
      </div>
      <button type="submit" class="btn-primary" style="padding:10px 24px;font-size:14px;">💾 Save & Apply</button>
    </div>
  </form>

  <!-- Card: Live Telemetry -->
  <div class="card">
    <div class="card-title">Live Hardware Telemetry</div>
    <div class="stat-grid">
      <div class="stat-box">
        <div class="stat-label">Active Screen</div>
        <div class="stat-val" id="teleScreen">Loading...</div>
      </div>
      <div class="stat-box">
        <div class="stat-label">Free Heap RAM</div>
        <div class="stat-val" id="teleHeap">-- KB</div>
      </div>
      <div class="stat-box">
        <div class="stat-label">Wi-Fi Signal</div>
        <div class="stat-val" id="teleWifi">-- dBm</div>
      </div>
      <div class="stat-box">
        <div class="stat-label">System Uptime</div>
        <div class="stat-val" id="teleUptime">--</div>
      </div>
      <div class="stat-box">
        <div class="stat-label">Weather Status</div>
        <div class="stat-val" id="teleWeather">--</div>
      </div>
      <div class="stat-box">
        <div class="stat-label">Device IP</div>
        <div class="stat-val" id="teleIp" style="font-size:14px;">--</div>
      </div>
    </div>
  </div>
</div>

<script>
const SCREENS = [
  { group: "1. Forecast Timeline", list: [
    { id: 0, name: "1. Current Overview" },
    { id: 1, name: "2. Hourly (1 - 6h)" },
    { id: 2, name: "3. Hourly (7 - 12h)" },
    { id: 3, name: "4. 24h Temp & Rain Graph" },
    { id: 4, name: "5. 5-Day Forecast" }
  ]},
  { group: "2. Atmospheric & Environmental Health", list: [
    { id: 5, name: "6. Atmospheric Details" },
    { id: 6, name: "7. Wind Dynamics & Radar" },
    { id: 7, name: "8. Precipitation & Moisture" },
    { id: 8, name: "9. Air Quality Index (AQI)" },
    { id: 9, name: "10. Solar & UV Radiation" },
    { id: 10, name: "11. Sun & Daylight Environment" }
  ]},
  { group: "3. Astronomy & Living Indices", list: [
    { id: 11, name: "12. Lunar Moon Phase & Sky" },
    { id: 12, name: "13. Regional Metros Radar" },
    { id: 13, name: "14. Outdoor & Living Comfort" }
  ]},
  { group: "4. India Top Headlines", list: [
    { id: 14, name: "15. India News (Stories 1-3)" },
    { id: 15, name: "16. India News (Stories 4-6)" }
  ]},
  { group: "5. Financial Markets & Global Time", list: [
    { id: 16, name: "17. Indian Stock Market" },
    { id: 17, name: "18. Commodities & Forex Radar" },
    { id: 18, name: "19. Global Financial Clocks" }
  ]},
  { group: "6. System Diagnostics", list: [
    { id: 19, name: "20. System Status & Alerts" }
  ]}
];

function buildScreenCheckboxes() {
  const container = document.getElementById("screensContainer");
  const jumpSel = document.getElementById("jumpScreenSelect");
  let html = "";
  
  SCREENS.forEach(g => {
    html += `<div class="screen-group">
      <div class="screen-group-title">${g.group}</div>
      <div class="screen-grid">`;
    g.list.forEach(s => {
      html += `<label class="screen-item">
        <input type="checkbox" name="screen_${s.id}" id="scr_${s.id}">
        <span>${s.name}</span>
      </label>`;

      const opt = document.createElement("option");
      opt.value = s.id;
      opt.textContent = s.name;
      jumpSel.appendChild(opt);
    });
    html += `</div></div>`;
  });
  container.innerHTML = html;
}

function showToast(msg) {
  const t = document.getElementById("toast");
  t.textContent = msg;
  t.classList.add("show");
  setTimeout(() => t.classList.remove("show"), 3000);
}

function setLoc(name, lat, lon) {
  document.getElementById("locationName").value = name;
  document.getElementById("locationLat").value = lat;
  document.getElementById("locationLon").value = lon;
}

function toggleAllScreens(enable) {
  for (let i = 0; i < 20; i++) {
    const el = document.getElementById("scr_" + i);
    if (el) el.checked = enable;
  }
}

async function loadSettings() {
  try {
    const res = await fetch("/api/settings");
    const d = await res.json();
    document.getElementById("autoScroll").checked = d.autoScroll;
    document.getElementById("scrollDuration").value = d.scrollDuration;
    document.getElementById("weatherInterval").value = d.weatherInterval;
    document.getElementById("newsInterval").value = d.newsInterval;
    document.getElementById("marketInterval").value = d.marketInterval;
    document.getElementById("locationName").value = d.locationName;
    document.getElementById("locationLat").value = d.locationLat;
    document.getElementById("locationLon").value = d.locationLon;

    const mask = d.enabledMask;
    for (let i = 0; i < 20; i++) {
      const el = document.getElementById("scr_" + i);
      if (el) el.checked = ((mask & (1 << i)) !== 0);
    }
  } catch (err) {
    console.error("Failed to load settings:", err);
  }
}

async function saveSettings(e) {
  e.preventDefault();
  const form = document.getElementById("settingsForm");
  const formData = new FormData(form);
  try {
    const res = await fetch("/api/settings", {
      method: "POST",
      body: formData
    });
    if (res.ok) {
      showToast("Settings Saved & Applied!");
    } else {
      showToast("Error saving settings.");
    }
  } catch (err) {
    showToast("Network Error: " + err.message);
  }
}

async function sendControl(action) {
  try {
    const res = await fetch("/api/control?action=" + action, { method: "POST" });
    if (res.ok) {
      showToast("Command Executed: " + action);
    }
  } catch (err) {
    console.error(err);
  }
}

function jumpToScreen(idx) {
  if (idx !== "") {
    fetch("/api/control?action=goto&screen=" + idx, { method: "POST" });
    showToast("Switched to Screen " + (parseInt(idx) + 1));
    document.getElementById("jumpScreenSelect").value = "";
  }
}

async function pollTelemetry() {
  try {
    const res = await fetch("/api/status");
    const d = await res.json();
    document.getElementById("badgeIp").textContent = d.ip + " (" + d.rssi + " dBm)";
    document.getElementById("teleScreen").textContent = d.screenName + " (" + (d.screenIdx + 1) + "/20)";
    document.getElementById("teleHeap").textContent = Math.round(d.freeHeap / 1024) + " KB";
    document.getElementById("teleWifi").textContent = d.rssi + " dBm (" + d.ssid + ")";
    document.getElementById("teleUptime").textContent = d.uptime;
    document.getElementById("teleWeather").textContent = d.weatherValid ? "Connected" : "Pending";
    document.getElementById("teleIp").textContent = d.ip;
  } catch (err) {
    // console.log("Telemetry polling error", err);
  }
}

window.addEventListener("DOMContentLoaded", () => {
  buildScreenCheckboxes();
  loadSettings();
  pollTelemetry();
  setInterval(pollTelemetry, 3000);
});
</script>
</body>
</html>
)rawliteral";

const char* WebPortal::getScreenName(int idx) {
    switch (idx) {
        case 0: return "Current Weather";
        case 1: return "Hourly (1 - 6h)";
        case 2: return "Hourly (7 - 12h)";
        case 3: return "24h Graph Trend";
        case 4: return "5-Day Forecast";
        case 5: return "Atmospheric Details";
        case 6: return "Wind Dynamics";
        case 7: return "Precip & Moisture";
        case 8: return "Air Quality (AQI)";
        case 9: return "Solar & UV Index";
        case 10: return "Sun & Daylight";
        case 11: return "Moon Astronomy";
        case 12: return "Regional Metros";
        case 13: return "Living Comfort Index";
        case 14: return "India News (1 - 3)";
        case 15: return "India News (4 - 6)";
        case 16: return "Stock Market (Top Shares)";
        case 17: return "Commodities & Forex";
        case 18: return "Global World Clocks";
        case 19: return "System Status & Alerts";
        default: return "Unknown Screen";
    }
}

void WebPortal::clearFlags() {
    _flags.nextScreen = false;
    _flags.prevScreen = false;
    _flags.gotoScreen = -1;
    _flags.refreshWeather = false;
    _flags.refreshNews = false;
    _flags.refreshMarket = false;
    _flags.reboot = false;
}

void WebPortal::handleRoot() {
    _server.send_P(200, "text/html", INDEX_HTML);
}

void WebPortal::handleApiStatus() {
    uint32_t sec = millis() / 1000;
    uint32_t m = (sec / 60) % 60;
    uint32_t h = (sec / 3600);
    uint32_t s = sec % 60;
    char uptimeBuf[32];
    snprintf(uptimeBuf, sizeof(uptimeBuf), "%uh %um %us", h, m, s);

    char json[320];
    snprintf(json, sizeof(json),
        "{"
        "\"ip\":\"%s\","
        "\"ssid\":\"%s\","
        "\"rssi\":%d,"
        "\"freeHeap\":%u,"
        "\"uptime\":\"%s\","
        "\"screenIdx\":%d,"
        "\"screenName\":\"%s\","
        "\"weatherValid\":%s"
        "}",
        wifiMgr.getIP().c_str(),
        wifiMgr.getSSID(),
        wifiMgr.getRSSI(),
        ESP.getFreeHeap(),
        uptimeBuf,
        (int)_currentScreen,
        getScreenName((int)_currentScreen),
        weatherData.valid ? "true" : "false"
    );

    _server.send(200, "application/json", json);
}

void WebPortal::handleApiGetSettings() {
    const AppSettings& s = settingsMgr.getSettings();

    char json[450];
    snprintf(json, sizeof(json),
        "{"
        "\"autoScroll\":%s,"
        "\"scrollDuration\":%u,"
        "\"weatherInterval\":%u,"
        "\"newsInterval\":%u,"
        "\"marketInterval\":%u,"
        "\"enabledMask\":%u,"
        "\"locationName\":\"%s\","
        "\"locationLat\":\"%s\","
        "\"locationLon\":\"%s\""
        "}",
        s.autoScrollEnabled ? "true" : "false",
        s.scrollDurationSec,
        s.weatherIntervalMin,
        s.newsIntervalMin,
        s.marketIntervalMin,
        s.enabledScreensMask,
        s.locationName,
        s.locationLat,
        s.locationLon
    );

    _server.send(200, "application/json", json);
}

void WebPortal::handleApiPostSettings() {
    AppSettings& s = settingsMgr.getSettings();

    if (_server.hasArg("scrollDuration")) {
        int val = _server.arg("scrollDuration").toInt();
        if (val >= 3 && val <= 300) s.scrollDurationSec = val;
    }

    if (_server.hasArg("weatherInterval")) {
        int val = _server.arg("weatherInterval").toInt();
        if (val >= 3 && val <= 180) s.weatherIntervalMin = val;
    }

    if (_server.hasArg("newsInterval")) {
        int val = _server.arg("newsInterval").toInt();
        if (val >= 5 && val <= 180) s.newsIntervalMin = val;
    }

    if (_server.hasArg("marketInterval")) {
        int val = _server.arg("marketInterval").toInt();
        if (val >= 5 && val <= 180) s.marketIntervalMin = val;
    }

    s.autoScrollEnabled = _server.hasArg("autoScroll");

    if (_server.hasArg("locationName") && _server.arg("locationName").length() > 0) {
        strncpy(s.locationName, _server.arg("locationName").c_str(), sizeof(s.locationName) - 1);
        s.locationName[sizeof(s.locationName) - 1] = '\0';
    }

    if (_server.hasArg("locationLat") && _server.arg("locationLat").length() > 0) {
        strncpy(s.locationLat, _server.arg("locationLat").c_str(), sizeof(s.locationLat) - 1);
        s.locationLat[sizeof(s.locationLat) - 1] = '\0';
    }

    if (_server.hasArg("locationLon") && _server.arg("locationLon").length() > 0) {
        strncpy(s.locationLon, _server.arg("locationLon").c_str(), sizeof(s.locationLon) - 1);
        s.locationLon[sizeof(s.locationLon) - 1] = '\0';
    }

    // Build enabled screen mask from screen_0 ... screen_19 arguments
    uint32_t newMask = 0;
    for (int i = 0; i < SCREEN_COUNT; i++) {
        char argKey[16];
        snprintf(argKey, sizeof(argKey), "screen_%d", i);
        if (_server.hasArg(argKey)) {
            newMask |= (1UL << i);
        }
    }
    // If user unchecked everything, default to screen 0
    if (newMask == 0) newMask = 1UL;
    s.enabledScreensMask = newMask;

    // Save to EEPROM
    bool saved = settingsMgr.save();

    Serial.printf("[WebPortal] Settings updated via web! Mask: 0x%X, Dwell: %ds, AutoScroll: %d\n",
        s.enabledScreensMask, s.scrollDurationSec, s.autoScrollEnabled);

    _server.send(saved ? 200 : 500, "text/plain", saved ? "OK" : "ERROR");
}

void WebPortal::handleApiControl() {
    String action = _server.arg("action");
    Serial.printf("[WebPortal] Remote action requested: %s\n", action.c_str());

    if (action == "next") {
        _flags.nextScreen = true;
    } else if (action == "prev") {
        _flags.prevScreen = true;
    } else if (action == "goto") {
        if (_server.hasArg("screen")) {
            int scr = _server.arg("screen").toInt();
            if (scr >= 0 && scr < SCREEN_COUNT) {
                _flags.gotoScreen = scr;
            }
        }
    } else if (action == "refresh_weather") {
        _flags.refreshWeather = true;
    } else if (action == "refresh_news") {
        _flags.refreshNews = true;
    } else if (action == "refresh_market") {
        _flags.refreshMarket = true;
    } else if (action == "reboot") {
        _rebootScheduledTime = millis() + 1000;
        _flags.reboot = true;
    }

    _server.send(200, "text/plain", "OK");
}

void WebPortal::handleNotFound() {
    _server.send(404, "text/plain", "404 Not Found");
}

void WebPortal::setupRoutes() {
    _server.on("/", HTTP_GET, std::bind(&WebPortal::handleRoot, this));
    _server.on("/api/status", HTTP_GET, std::bind(&WebPortal::handleApiStatus, this));
    _server.on("/api/settings", HTTP_GET, std::bind(&WebPortal::handleApiGetSettings, this));
    _server.on("/api/settings", HTTP_POST, std::bind(&WebPortal::handleApiPostSettings, this));
    _server.on("/api/control", HTTP_POST, std::bind(&WebPortal::handleApiControl, this));
    _server.onNotFound(std::bind(&WebPortal::handleNotFound, this));
}

void WebPortal::begin() {
    setupRoutes();
    _server.begin();
    Serial.printf("[WebPortal] Web Server started at http://%s/\n", wifiMgr.getIP().c_str());
}

void WebPortal::update() {
    _server.handleClient();

    if (_rebootScheduledTime > 0 && millis() >= _rebootScheduledTime) {
        Serial.println("[WebPortal] Executing scheduled reboot...");
        delay(100);
        ESP.restart();
    }
}

