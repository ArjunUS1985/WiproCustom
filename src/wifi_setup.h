#ifndef WIFI_SETUP_H
#define WIFI_SETUP_H

#include <Arduino.h>
#include "settings.h"

class WifiManager {
public:
    /**
     * @brief Initialize WiFi: load creds from LittleFS, try STA, fallback to AP.
     * @param forceAp  If true, skip STA and go straight to AP mode.
     */
    void begin(bool forceAp = false);

    /**
     * @brief Save WiFi credentials to LittleFS and reboot.
     */
    void saveCredentials(const String& ssid, const String& pass);

    /**
     * @brief Clear stored credentials from LittleFS.
     */
    void clearCredentials();

    /**
     * @brief Check if WiFi credentials are stored.
     */
    bool hasCredentials();

    /**
     * @brief Perform a WiFi scan. Returns JSON string of networks.
     */
    String scanNetworks();

    /**
     * @brief Get current WiFi mode.
     */
    bool isApMode() const { return _apMode; }

    /**
     * @brief Get IP address as string.
     */
    String getIp() const;

    /**
     * @brief Get RSSI.
     */
    int getRssi() const;

private:
    bool _apMode = false;

    bool loadCredentials(String& ssid, String& pass);
    void enterApMode();
    bool connectSta(const String& ssid, const String& pass);
};

#endif // WIFI_SETUP_H
