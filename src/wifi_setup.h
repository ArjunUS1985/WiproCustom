#ifndef WIFI_SETUP_H
#define WIFI_SETUP_H

#include <Arduino.h>
#include "settings.h"

/**
 * @brief WiFi state machine — ensures AP and STA are never active
 *        simultaneously to avoid connection issues on BK7231T.
 *
 * States:
 *   AP_ONLY            — pure AP mode (no STA). Entered when no saved creds.
 *   STA_CONNECTING     — pure STA mode, trying to connect/reconnect.
 *                        After 5 failed attempts, transitions to AP_WITH_STA_RETRY.
 *   STA_CONNECTED      — pure STA mode, connected.
 *   AP_WITH_STA_RETRY  — AP active. Periodically stops AP, tries STA,
 *                        restarts AP if STA fails.
 */
enum class WifiState : uint8_t {
    AP_ONLY,
    STA_CONNECTING,
    STA_CONNECTED,
    AP_WITH_STA_RETRY
};

class WifiManager {
public:
    void begin(bool forceAp = false);

    /**
     * @brief Call in loop() — drives the WiFi state machine.
     */
    void tick();

    void saveCredentials(const String& ssid, const String& pass);
    void clearCredentials();
    bool hasCredentials();
    String scanNetworks();

    bool isApMode() const { return _apActive; }
    bool isStaConnected() const;

    String getIp() const;
    int getRssi() const;
    String getSsid() const;

    /**
     * @brief Stop AP mode (no-op if AP isn't active).
     */
    void stopAp();

private:
    WifiState     _state         = WifiState::AP_ONLY;
    bool          _apActive      = false;
    uint8_t       _staRetryCount = 0;    ///< Consecutive STA failures
    unsigned long _lastStaAttempt = 0;   ///< Timestamp of last STA attempt

    static constexpr uint8_t MAX_STA_RETRIES = 5;

    bool loadCredentials(String& ssid, String& pass);
    void enterApMode();           ///< Start pure AP (no STA)
    void stopApInternal();        ///< Stop AP without serial logging (internal use)
    bool connectSta(const String& ssid, const String& pass);  ///< Blocking STA attempt
    void tryConnectSta();         ///< Non-blocking STA start
};

#endif // WIFI_SETUP_H
