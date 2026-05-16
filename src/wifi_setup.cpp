#include "wifi_setup.h"
#include <WiFi.h>

// Connection timeout: give enough time for slow routers / DHCP
#define STA_TIMEOUT_MS 30000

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
        if (connectSta(ssid, pass)) {
            _apMode = false;
            return;
        }
    }

    // No valid creds or connection failed
    enterApMode();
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

bool WifiManager::connectSta(const String& ssid, const String& pass) {
    Serial.print(F("WiFi: Connecting to \""));
    Serial.print(ssid);
    Serial.print(F("\" "));

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());

    unsigned long start = millis();
    while (millis() - start < STA_TIMEOUT_MS) {
        int status = WiFi.status();
        if (status == WL_CONNECTED) {
            Serial.println();
            Serial.println(F("WiFi: Connected!"));
            Serial.print(F("WiFi: IP address: "));
            Serial.println(WiFi.localIP());

            // Enable auto-reconnect for robustness
            WiFi.setAutoReconnect(true);

            return true;
        }
        delay(500);
        Serial.print(".");
    }

    int status = WiFi.status();
    Serial.println();
    Serial.print(F("WiFi: Connection failed (status="));
    Serial.print(status);
    Serial.println(F(")"));
    return false;
}

void WifiManager::enterApMode() {
    _apMode = true;
    WiFi.mode(WIFI_AP);

    // Configure AP IP BEFORE starting softAP
    IPAddress local_ip(192, 168, 4, 1);
    IPAddress gateway(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);
    WiFi.softAPConfig(local_ip, gateway, subnet);

    // Derive SSID suffix from MAC
    uint8_t mac[6];
    WiFi.macAddress(mac);
    String suffix = String(mac[4], HEX) + String(mac[5], HEX);
    suffix.toUpperCase();

    // Open network (no password) — captive portal friendly
    String apSsid = "PowerStrip-" + suffix;
    WiFi.softAP(apSsid.c_str(), NULL, 1, false, 4);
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
    if (_apMode) return 0;
    return WiFi.RSSI();
}
