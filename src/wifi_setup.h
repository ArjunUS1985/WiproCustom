#ifndef WIFI_SETUP_H
#define WIFI_SETUP_H

#include <Arduino.h>
#include "settings.h"

class WifiManager {
public:
    void begin(bool forceAp = false);

    /**
     * @brief Call in loop() — retries STA connection if in AP+STA mode.
     */
    void tick();

    void saveCredentials(const String& ssid, const String& pass);
    void clearCredentials();
    bool hasCredentials();
    String scanNetworks();

    bool isApMode() const { return _apMode; }
    bool isStaConnected() const;

    String getIp() const;
    int getRssi() const;
    String getSsid() const;

    /**
     * @brief Stop AP mode once STA + time sync is complete.
     */
    void stopAp();

private:
    bool _apMode = false;
    unsigned long _lastStaRetry = 0;

    bool loadCredentials(String& ssid, String& pass);
    void enterApMode();       // AP + STA concurrent
    bool connectSta(const String& ssid, const String& pass);
};

#endif // WIFI_SETUP_H
