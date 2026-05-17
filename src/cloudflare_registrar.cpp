#include "cloudflare_registrar.h"
#include <WiFi.h>
#include <WiFiClient.h>

// ── Configuration — CUSTOMISE THESE ────────────────────────────────
// These are defaults; override via configure() at runtime.
// For production, store in settings or use build flags.
#define CF_WORKER_HOST   "powerstrip-registry.mymail-arjun.workers.dev"
#define CF_WRITE_TOKEN   "c2a66ac31028019154d86fa671618094cbc1247c64e646a9"
#define CF_DEVICE_ID     "powerstrip-1"
// ───────────────────────────────────────────────────────────────────

CloudflareRegistrar::CloudflareRegistrar() {
    configure(CF_WORKER_HOST, CF_WRITE_TOKEN, CF_DEVICE_ID);
}

void CloudflareRegistrar::configure(const String& workerHost,
                                     const String& writeToken,
                                     const String& deviceId) {
    _workerHost = workerHost;
    _writeToken = writeToken;
    _deviceId   = deviceId;
}

void CloudflareRegistrar::registerDevice() {
    if (_registered) {
        Serial.println(F("CFReg: Already registered — skipping"));
        return;
    }
    if (_pending) {
        Serial.println(F("CFReg: Request already in flight"));
        return;
    }
    // Defer the HTTP call to tick() so the first attempt is also non-blocking.
    // The device continues normal operation while registration retries in the background.
    _pending = true;
    _retryCount = 0;
    _retryDelay = 0;   // tick() will attempt on next loop() iteration immediately
    _lastAttempt = 0;
}

void CloudflareRegistrar::tick() {
    if (_registered || !_pending) return;

    // Check if it's time to retry
    if (millis() - _lastAttempt < _retryDelay) return;

    if (_retryCount >= MAX_RETRIES) {
        Serial.println(F("CFReg: Max retries reached — giving up"));
        _pending = false;
        return;
    }

    if (_doRequest()) {
        _registered = true;
        _pending    = false;
        _retryCount = 0;
        Serial.println(F("CFReg: Registration successful on retry"));
        return;
    }

    // Exponential backoff with cap (first retry starts at 5s)
    _retryCount++;
    if (_retryDelay == 0) {
        _retryDelay = 5000;
    } else {
        _retryDelay = _retryDelay * 2;
    }
    if (_retryDelay > MAX_DELAY_MS) _retryDelay = MAX_DELAY_MS;
    _lastAttempt = millis();

    Serial.printf("CFReg: Retry %d/%d in %lus\n",
                  _retryCount, MAX_RETRIES, _retryDelay / 1000);
}

bool CloudflareRegistrar::_doRequest() {
    if (!WiFi.isConnected()) {
        Serial.println(F("CFReg: WiFi not connected — skipping request"));
        return false;
    }

    // Convert IP to string (IPAddress.toString() not available on BK7231T)
    IPAddress ipAddr = WiFi.localIP();
    char ipBuf[16];
    snprintf(ipBuf, sizeof(ipBuf), "%d.%d.%d.%d", ipAddr[0], ipAddr[1], ipAddr[2], ipAddr[3]);
    const String localIp = String(ipBuf);

    // Build URL: /register?token=WRITE_TOKEN&id=DEVICE_ID&ip=LOCAL_IP
    String url = "/register?token=" + _writeToken
               + "&id=" + _deviceId
               + "&ip=" + localIp;

    WiFiClient client;
    if (!client.connect(_workerHost.c_str(), 80)) {
        Serial.printf("CFReg: Connection to %s failed\n", _workerHost.c_str());
        return false;
    }

    // Send HTTP GET request
    client.print(String("GET ") + url + " HTTP/1.1\r\n"
               + "Host: " + _workerHost + "\r\n"
               + "Connection: close\r\n"
               + "\r\n");

    // Read response
    unsigned long timeout = millis() + 5000;
    while (!client.available() && millis() < timeout) {
        delay(10);
    }

    if (!client.available()) {
        Serial.println(F("CFReg: No response from server"));
        client.stop();
        return false;
    }

    // Read status line
    String statusLine = client.readStringUntil('\n');
    client.stop();

    // Expect "HTTP/1.1 200 OK" or similar
    int httpCode = 0;
    if (statusLine.startsWith("HTTP/1.1 ")) {
        httpCode = statusLine.substring(9, 12).toInt();
    }

    if (httpCode == 200) {
        Serial.printf("CFReg: Registered %s @ %s OK\n",
                      _deviceId.c_str(), localIp.c_str());
        return true;
    }

    Serial.printf("CFReg: Server returned HTTP %d for %s\n",
                  httpCode, statusLine.c_str());
    return false;
}
