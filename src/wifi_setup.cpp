#include "wifi_setup.h"
#include <WiFi.h>

#define STA_TIMEOUT_MS   15000   // connect attempt timeout
#define STA_RETRY_MS     30000   // retry STA connection every 30s

static Settings settings;

void WifiManager::begin(bool forceAp) {
    WiFi.mode(WIFI_OFF);
    delay(100);

    if (forceAp) {
        enterApMode();
        return;
    }

    String ssid, pass;
    if (loadCredentials(ssid, pass)) {
        // Try STA — if it connects, AP stays off
        if (connectSta(ssid, pass)) {
            _apMode = false;
            // Pure STA mode
            WiFi.mode(WIFI_STA);
            WiFi.setAutoReconnect(true);
            return;
        }
    }

    // STA failed or no creds — start AP+STA concurrent
    enterApMode();
}

void WifiManager::tick() {
    // If already connected to STA, nothing to do
    if (WiFi.status() == WL_CONNECTED) return;

    // Only retry if in AP+STA mode with saved credentials
    if (!_apMode) return;
    String ssid, pass;
    if (!loadCredentials(ssid, pass)) return;

    unsigned long now = millis();
    if (now - _lastStaRetry < STA_RETRY_MS) return;
    _lastStaRetry = now;

    Serial.println(F("WiFi: Retrying STA connection..."));
    // Don't block — non-blocking connect attempt
    WiFi.mode(WIFI_AP_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());

    // Quick non-blocking check (500ms)
    unsigned long start = millis();
    while (millis() - start < 500) {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println();
            Serial.println(F("WiFi: Reconnected!"));
            WiFi.setAutoReconnect(true);
            return;
        }
        delay(10);
    }
    Serial.println(F("WiFi: STA still unavailable"));
}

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

void WifiManager::enterApMode() {
    _apMode = true;
    // AP + STA concurrent — captive portal on AP, periodic STA retry
    WiFi.mode(WIFI_AP_STA);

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

    Serial.printf("WiFi: AP mode \"%s\" + periodic STA retry\n", apSsid.c_str());
}

void WifiManager::stopAp() {
    if (!_apMode) return;
    Serial.println(F("WiFi: STA connected — stopping AP"));
    WiFi.softAPdisconnect(true);  // Disconnect and disable AP
    _apMode = false;
}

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
    if (_apMode) {
        IPAddress ip = WiFi.softAPIP();
        snprintf(buf, sizeof(buf), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
        return String(buf);
    }
    IPAddress ip = WiFi.localIP();
    snprintf(buf, sizeof(buf), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
    return String(buf);
}

int WifiManager::getRssi() const {
    if (_apMode && WiFi.status() != WL_CONNECTED) return 0;
    return WiFi.RSSI();
}

String WifiManager::getSsid() const {
    if (WiFi.status() == WL_CONNECTED) return WiFi.SSID();
    return "";
}
