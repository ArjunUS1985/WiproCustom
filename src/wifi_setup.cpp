#include "wifi_setup.h"
#include <WiFi.h>

#define STA_TIMEOUT_MS   15000   // connect attempt timeout (blocking)
#define STA_RETRY_MS     300000   // retry interval in AP_WITH_STA_RETRY state (5 min)

static Settings settings;

// ============================================================
// begin() — initial state based on saved creds
// ============================================================

void WifiManager::begin(bool forceAp) {
    WiFi.mode(WIFI_OFF);
    delay(100);

    // Disable WiFi power saving — keeps RF active, prevents brief drops
    WiFi.setSleep(false);

    if (forceAp) {
        Serial.println(F("WiFi: Force AP mode"));
        _state = WifiState::AP_ONLY;
        _apActive = true;
        _staRetryCount = 0;
        enterApMode();
        return;
    }

    String ssid, pass;
    if (!loadCredentials(ssid, pass)) {
        // No saved creds — pure AP, no STA activity at all
        Serial.println(F("WiFi: No saved credentials — pure AP mode"));
        _state = WifiState::AP_ONLY;
        _apActive = true;
        _staRetryCount = 0;
        enterApMode();
        return;
    }

    // Have credentials — attempt STA (pure STA, no AP)
    _state = WifiState::STA_CONNECTING;
    _apActive = false;
    _staRetryCount = 0;
    _lastStaAttempt = 0;

    // First attempt is blocking (so we don't hang setup forever in a weird state)
    if (connectSta(ssid, pass)) {
        _state = WifiState::STA_CONNECTED;
        _apActive = false;
        _staRetryCount = 0;
        WiFi.setAutoReconnect(true);
        Serial.println(F("WiFi: Initial connection OK — pure STA mode"));
        return;
    }

    // First attempt failed — tick() handles retries 2-5 in pure STA,
    // then transitions to AP_WITH_STA_RETRY after 5 total failures.
    _staRetryCount = 1;
    _lastStaAttempt = millis();
    Serial.printf("WiFi: Initial connect failed (attempt 1/%d) — retrying in background\n",
                  MAX_STA_RETRIES);
}

// ============================================================
// tick() — WiFi state machine
// ============================================================

void WifiManager::tick() {
    unsigned long now = millis();

    switch (_state) {

    // ── STA_CONNECTED ─────────────────────────────────────────
    case WifiState::STA_CONNECTED: {
        if (WiFi.status() == WL_CONNECTED) {
            _lastStaAttempt = now;
            return;
        }
        // WiFi lost — start reconnection attempts (pure STA, no AP)
        Serial.println(F("WiFi: Connection lost — reconnecting (pure STA)"));
        _state = WifiState::STA_CONNECTING;
        _staRetryCount = 0;
        _apActive = false;
        _lastStaAttempt = 0;   // triggers immediate attempt
        break;
    }

    // ── STA_CONNECTING ────────────────────────────────────────
    case WifiState::STA_CONNECTING: {
        // If a blocking connectSta() is running, it will report success via
        // WiFi.status() — check first.
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println(F("WiFi: Connected (pure STA)"));
            _state = WifiState::STA_CONNECTED;
            _staRetryCount = 0;
            _apActive = false;
            WiFi.setAutoReconnect(true);
            return;
        }

        // If this is the very first tick (lastStaAttempt == 0), start STA now
        String ssid, pass;
        if (!loadCredentials(ssid, pass)) {
            // Credentials vanished (shouldn't happen) — fall back to AP
            Serial.println(F("WiFi: Credentials lost — entering AP mode"));
            _state = WifiState::AP_ONLY;
            _apActive = true;
            enterApMode();
            return;
        }

        if (_lastStaAttempt == 0) {
            _lastStaAttempt = now;
            tryConnectSta();
            return;
        }

        // Wait for timeout before declaring failure
        if (now - _lastStaAttempt < STA_TIMEOUT_MS) return;

        // Timeout — check once more, then count as failure
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println(F("WiFi: Connected (pure STA)"));
            _state = WifiState::STA_CONNECTED;
            _staRetryCount = 0;
            _apActive = false;
            WiFi.setAutoReconnect(true);
            return;
        }

        _staRetryCount++;
        Serial.printf("WiFi: STA attempt %d/%d failed\n",
                      _staRetryCount, MAX_STA_RETRIES);

        if (_staRetryCount >= MAX_STA_RETRIES) {
            // 5 failures — enable AP but keep trying STA periodically
            Serial.println(F("WiFi: Max retries reached — enabling AP + background STA"));
            _state = WifiState::AP_WITH_STA_RETRY;
            _apActive = true;
            _lastStaAttempt = now;
            enterApMode();
            return;
        }

        // Retry again in pure STA mode
        _lastStaAttempt = now;
        tryConnectSta();
        break;
    }

    // ── AP_WITH_STA_RETRY ─────────────────────────────────────
    case WifiState::AP_WITH_STA_RETRY: {
        if (now - _lastStaAttempt < STA_RETRY_MS) return;
        _lastStaAttempt = now;

        Serial.println(F("WiFi: Stopping AP to try STA connection..."));

        // Stop AP temporarily
        stopApInternal();
        _apActive = false;

        // Try STA (pure STA mode)
        String ssid, pass;
        if (!loadCredentials(ssid, pass)) {
            // Credentials lost while in AP_WITH_STA_RETRY — stay in AP only
            Serial.println(F("WiFi: Credentials lost — pure AP mode"));
            _state = WifiState::AP_ONLY;
            _apActive = true;
            enterApMode();
            return;
        }

        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid.c_str(), pass.c_str());

        // Wait for the connection attempt
        unsigned long start = millis();
        while (millis() - start < STA_TIMEOUT_MS) {
            if (WiFi.status() == WL_CONNECTED) {
                Serial.println();
                Serial.println(F("WiFi: Reconnected via background STA!"));
                _state = WifiState::STA_CONNECTED;
                _staRetryCount = 0;
                _apActive = false;
                WiFi.setAutoReconnect(true);
                Serial.print(F("WiFi: IP address: "));
                Serial.println(WiFi.localIP());
                return;   // AP stays off
            }
            delay(200);
        }

        // STA still unavailable — restart AP
        Serial.println(F("WiFi: STA still unavailable — restarting AP"));
        _apActive = true;
        enterApMode();
        break;
    }

    // ── AP_ONLY ───────────────────────────────────────────────
    case WifiState::AP_ONLY: {
        // AP is running, no STA activity. Check if creds were saved
        // via the web portal (device will reboot, but check anyway).
        String ssid, pass;
        if (loadCredentials(ssid, pass)) {
            Serial.println(F("WiFi: Credentials detected — switching to STA mode"));
            _state = WifiState::STA_CONNECTING;
            _staRetryCount = 0;
            _apActive = false;
            stopApInternal();
            _lastStaAttempt = 0;   // immediate attempt on next tick
        }
        break;
    }
    }
}

// ============================================================
// Credential helpers
// ============================================================

bool WifiManager::loadCredentials(String& ssid, String& pass) {
    if (!settings.load()) return false;
    ssid = String(settings.getSsid());
    pass = String(settings.getPass());
    return (ssid.length() > 0);
}

void WifiManager::saveCredentials(const String& ssid, const String& pass) {
    settings.save(ssid, pass);
}

void WifiManager::clearCredentials() {
    settings.clear();
}

bool WifiManager::hasCredentials() {
    return settings.load();
}

bool WifiManager::isStaConnected() const {
    return (WiFi.status() == WL_CONNECTED);
}

// ============================================================
// connectSta() — blocking STA connect (used only for first attempt)
// ============================================================

bool WifiManager::connectSta(const String& ssid, const String& pass) {
    Serial.print(F("WiFi: Connecting to \""));
    Serial.print(ssid);
    Serial.print(F("\" "));

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());

    unsigned long start = millis();
    while (millis() - start < STA_TIMEOUT_MS) {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println();
            Serial.println(F("WiFi: Connected!"));
            Serial.print(F("WiFi: IP address: "));
            Serial.println(WiFi.localIP());
            WiFi.setAutoReconnect(true);
            return true;
        }
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.print(F("WiFi: Connection failed (status="));
    Serial.print(WiFi.status());
    Serial.println(F(")"));
    return false;
}

// ============================================================
// tryConnectSta() — non-blocking STA start
// ============================================================

void WifiManager::tryConnectSta() {
    String ssid, pass;
    if (!loadCredentials(ssid, pass)) return;

    Serial.printf("WiFi: Trying STA (attempt %d/%d)...\n",
                  _staRetryCount + 1, MAX_STA_RETRIES);

    WiFi.mode(WIFI_STA);       // Pure STA — no AP
    WiFi.begin(ssid.c_str(), pass.c_str());
}

// ============================================================
// AP management — pure AP (no STA simultaneously)
// ============================================================

void WifiManager::enterApMode() {
    _apActive = true;
    WiFi.mode(WIFI_AP);   // Pure AP — no STA

    IPAddress local_ip(192, 168, 4, 1);
    IPAddress gateway(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);
    WiFi.softAPConfig(local_ip, gateway, subnet);

    uint8_t mac[6];
    WiFi.macAddress(mac);
    String suffix = String(mac[4], HEX) + String(mac[5], HEX);
    suffix.toUpperCase();

    String apSsid = "PowerStrip-" + suffix;
    WiFi.softAP(apSsid.c_str(), NULL, 1, false, 4);

    const char* stateLabel =
        (_state == WifiState::AP_ONLY) ? "AP only" :
        (_state == WifiState::AP_WITH_STA_RETRY) ? "AP + background STA retry" : "AP";
    Serial.printf("WiFi: AP mode \"%s\" (%s)\n", apSsid.c_str(), stateLabel);
}

void WifiManager::stopApInternal() {
    if (!_apActive) return;
    WiFi.softAPdisconnect(true);
    _apActive = false;
}

void WifiManager::stopAp() {
    if (!_apActive) return;
    Serial.println(F("WiFi: STA connected — stopping AP"));
    WiFi.softAPdisconnect(true);
    _apActive = false;
}

// ============================================================
// Network info helpers
// ============================================================

String WifiManager::scanNetworks() {
    int n = WiFi.scanNetworks();
    String json = "[";
    for (int i = 0; i < n; i++) {
        if (i > 0) json += ",";
        json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + ",\"open\":" + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false") + "}";
    }
    json += "]";
    return json;
}

String WifiManager::getIp() const {
    char buf[16];
    if (_apActive) {
        IPAddress ip = WiFi.softAPIP();
        snprintf(buf, sizeof(buf), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
        return String(buf);
    }
    IPAddress ip = WiFi.localIP();
    snprintf(buf, sizeof(buf), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
    return String(buf);
}

int WifiManager::getRssi() const {
    if (_apActive && WiFi.status() != WL_CONNECTED) return 0;
    return WiFi.RSSI();
}

String WifiManager::getSsid() const {
    if (WiFi.status() == WL_CONNECTED) return WiFi.SSID();
    return "";
}
