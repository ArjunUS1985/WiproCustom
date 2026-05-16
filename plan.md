## Plan: BK7231T Power Strip Firmware (PlatformIO + LibreTiny)

**TL;DR** — Create a PlatformIO project using `libretiny` platform with Arduino framework for BK7231T to control a 4-relay power strip with LED, physical button (AP-mode reset + toggle-all), OTA updates, and a web portal for relay control.

---

### Phase 1: Project Scaffolding

**Step 1.1** — Create `platformio.ini` at project root
- Platform: `libretiny` (from PlatformIO registry, `kuba2k2/libretiny`)
- Board: `generic-bk7231t-qfn32-tuya`
- Framework: `arduino`
- Enable LittleFS for web assets (`board_build.filesystem = littlefs`)
- Set serial monitor speed and upload port defaults
- No extra `lib_deps` needed — WiFi, WebServer, Update, LittleFS are all built-in to LibreTiny Arduino core

**Step 1.2** — Create `src/` directory structure:
- `src/main.cpp` — entry point, setup/loop
- `src/pins.h` — pin definitions and constants
- `src/relays.h` / `src/relays.cpp` — relay control logic
- `src/button.h` / `src/button.cpp` — button handling (boot-long-press for AP reset, runtime toggle)
- `src/wifi_setup.h` / `src/wifi_setup.cpp` — WiFi STA/AP management, credential persistence
- `src/web_portal.h` / `src/web_portal.cpp` — web server, REST API, OTA endpoint, HTML serving
- `src/led.h` / `src/led.cpp` — LED control

**Step 1.3** — Create `data/www/` directory for web assets (LittleFS):
- `data/www/index.html` — web portal UI with relay toggle switches
- `data/www/style.css` — styling
- `data/www/script.js` — AJAX calls to REST API

---

### Phase 2: Hardware Layer (pins, relays, LED, button)

**Step 2.1** — `src/pins.h` — Pin definitions

| Pin | Function | Notes |
|-----|----------|-------|
| P26 | RELAY_1 | PWM5 capable |
| P14 | RELAY_2 | Standard GPIO |
| P7  | RELAY_3 | PWM1 capable |
| P6  | RELAY_4 | PWM0 capable |
| P10 | LED | RXD1 — keep LOW (active-low indicator); set OUTPUT, digitalWrite LOW in setup |
| P1  | BUTTON | RXD2 — INPUT_PULLUP, physical button to GND |

- All relays default OFF (active-high assumed, configurable via `RELAY_ACTIVE_STATE` macro)
- Button uses `INPUT_PULLUP` — pressed = LOW

**Step 2.2** — `src/relays.h/.cpp` — Relay control
- `RelayController` class managing 4 relays via an array
- `void begin()` — initialize all pins LOW
- `void setRelay(int index, bool on)` — set individual relay
- `void setAll(bool on)` — toggle all relays
- `bool getRelay(int index)` — read current state
- `void toggleAll()` — invert all relay states
- Store state in a `bool relays[4]` array (also serves as truth for web API)

**Step 2.3** — `src/led.h/.cpp` — LED control
- Simple: `digitalWrite(P10, LOW)` in `begin()` to keep LED off
- Optional: blink pattern for status (WiFi connecting, AP mode, OTA in progress)

**Step 2.4** — `src/button.h/.cpp` — Button handler
- **Boot-time check**: In `setup()`, read P1. If LOW, start 5-second countdown. If still LOW after 5s → clear WiFi credentials (LittleFS), set flag to enter AP-only mode, then reboot.
- **Runtime**: Attach interrupt or poll in loop. On press (with 50ms debounce), call `RelayController::toggleAll()`.
- Use a simple state machine: IDLE → DEBOUNCE → PRESSED → RELEASED
- Track press count for potential future multi-press patterns

---

### Phase 3: WiFi Management

**Step 3.1** — `src/wifi_setup.h/.cpp` — WiFi manager
- On boot: try to load SSID/password from LittleFS (`/wifi.cfg`)
- If credentials exist → attempt STA connection with 15s timeout
- If connection fails OR credentials missing OR AP-flag set → enter AP mode
- AP mode: SSID = `PowerStrip-XXXX` (last 4 of MAC), password = `config123`, IP = `192.168.4.1`
- Save new WiFi credentials via web API → reboot into STA mode
- Use `WiFi.waitForConnectResult()` or polling `WiFi.status()` loop

**Step 3.2** — Credential storage
- Simple JSON or key=value file on LittleFS: `/wifi.cfg`
- Format: `ssid=MyWiFi\npass=MyPassword`
- Write via web portal "Save WiFi" endpoint

---

### Phase 4: Web Portal

**Step 4.1** — `src/web_portal.h/.cpp` — Web server setup
- Use `WebServer` class (built-in, ESP8266-compatible, available in LibreTiny) on port 80
- Serve static files from LittleFS: `server.serveStatic("/", LittleFS, "/www/")`
- Fallback: if LittleFS mount fails, serve a minimal inline HTML from PROGMEM

**Step 4.2** — REST API endpoints:
| Method | Path | Action |
|--------|------|--------|
| GET | `/api/status` | Return JSON: `{"relays":[0,1,0,0],"wifi":"connected","rssi":-45,"ip":"192.168.1.5"}` |
| POST | `/api/relay` | Body: `{"id":0,"state":1}` → set relay 0 to ON |
| POST | `/api/all` | Body: `{"state":1}` → set all relays on/off |
| POST | `/api/wifi` | Body: `{"ssid":"...","pass":"..."}` → save & reboot |
| GET | `/api/wifi/scan` | Return list of nearby networks |
| POST | `/api/reset` | Clear WiFi config, reboot into AP mode |

**Step 4.3** — `data/www/index.html` — Web portal UI
- Clean single-page app
- Header: "Power Strip Control" with WiFi status indicator
- 4 toggle switches (styled checkboxes or slider toggles) with labels: Switch 1, Switch 2, Switch 3, Switch 4
- "All On" / "All Off" buttons
- WiFi configuration section (scan + connect)
- OTA firmware upload section (drag-drop or file picker)
- Uses fetch() API in JavaScript to call REST endpoints
- Auto-refresh status every 2 seconds

---

### Phase 5: OTA Updates

**Step 5.1** — OTA endpoint in web server
- Add `POST /api/ota` endpoint using `Update` class (LibreTiny built-in)
- Handle multipart file upload via `server.upload()` callback
- Flow: `Update.begin(size)` → `Update.write(buf, len)` in chunks → `Update.end(true)` → `ESP.restart()`
- Show progress to user (return JSON with bytes written / total)
- The OTA file format is `.uf2` (generated by PlatformIO build automatically)

---

### Phase 6: Main Integration

**Step 6.1** — `src/main.cpp` — Wire everything together

```
setup():
  1. Serial.begin(115200)
  2. LittleFS.begin()
  3. LED init (off)
  4. Relays init (all off)
  5. Button boot-check (5s AP-reset detection)
  6. WiFi setup (STA or AP)
  7. Web server setup (routes + static files)
  8. OTA endpoint setup
  9. Print IP address to Serial

loop():
  1. Button.poll() — handle runtime toggle
  2. server.handleClient() — web server
  3. LED status blink (non-blocking, using millis())
```

---

### Relevant Files (all to be created)

- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/platformio.ini`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/main.cpp`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/pins.h`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/relays.h`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/relays.cpp`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/button.h`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/button.cpp`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/led.h`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/led.cpp`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/wifi_setup.h`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/wifi_setup.cpp`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/web_portal.h`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/src/web_portal.cpp`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/data/www/index.html`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/data/www/style.css`
- `/Users/arjunbhattacharjee/Dev_Work/WiproCustom/data/www/script.js`

---

### Verification

1. **Build**: `pio run` compiles without errors for `generic-bk7231t-qfn32-tuya`
2. **Flash**: `pio run --target upload` succeeds via UART (`ltchiptool`)
3. **AP Mode**: On first boot (no WiFi config), device broadcasts `PowerStrip-XXXX` AP. Connect & visit `http://192.168.4.1` — web portal loads.
4. **Relay Control**: Toggle switches in web UI change relay states (verify with multimeter on pins P26, P14, P7, P6)
5. **Button Toggle**: Press button → all relays toggle state. Press again → toggle back.
6. **Button AP Reset**: Hold button during boot for 5+ seconds → device clears WiFi & enters AP mode
7. **WiFi Config**: Enter SSID/password in web portal → device connects to network → accessible via router IP
8. **OTA**: Upload new `.uf2` firmware via web portal OTA section → device reboots with new firmware
9. **LED**: P10 stays LOW (LED off); blinks during WiFi connecting / OTA

---

### Decisions

- **Framework**: Arduino (not native SDK) — provides familiar pinMode/digitalWrite/WiFi/WebServer APIs, faster development
- **Board**: `generic-bk7231t-qfn32-tuya` — generic board definition for BK7231T QFN32 Tuya modules; user's custom PCB with bare BK7231T should use this
- **Web Server**: Built-in `WebServer` (not AsyncWebServer) — simpler, no external deps, sufficient for relay control
- **Persistence**: LittleFS for WiFi credentials and web assets — built into LibreTiny, no extra library needed
- **OTA**: UF2 format via Update class — LibreTiny's native OTA mechanism, PlatformIO auto-generates `.uf2` output
- **Relay active state**: Default to active-HIGH (`RELAY_ACTIVE_STATE = HIGH`). Easily changed via constant in `pins.h`

### Further Considerations

1. **Relay active polarity**: The plan assumes active-HIGH relays (HIGH = ON). If your relay module is active-LOW, change `RELAY_ACTIVE_STATE` to `LOW` in `pins.h`. This is a single-line change.
2. **P10 (RXD1) as LED**: P10 is UART RX1 — after boot, it's available as GPIO. But during flashing, it's used for UART. This should be fine as long as we set it LOW in `setup()` after Serial is initialized on a different UART.
3. **P1 (RXD2) as button**: P1 is UART RX2. Using `INPUT_PULLUP` should work after boot. The 5-second boot check happens early in `setup()` before WiFi/WebServer init.
