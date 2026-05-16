#ifndef NTP_CLIENT_H
#define NTP_CLIENT_H

#include <Arduino.h>
#include <WiFiUdp.h>

// IST (Indian Standard Time) = UTC + 5:30
#define NTP_IST_OFFSET    19800  // seconds (5*3600 + 30*60)
#define NTP_PACKET_SIZE   48
#define NTP_DEFAULT_PORT  123
#define NTP_TIMEOUT_MS    5000

class NtpClient {
public:
    NtpClient();

    /**
     * @brief Start a non-blocking NTP request.
     * Returns immediately; call tick() to process response.
     */
    void request();

    /**
     * @brief Call in loop() to process NTP response.
     * Sets _synced flag on success.
     */
    void tick();

    /**
     * @brief Whether time has been successfully synced.
     */
    bool isSynced() const { return _synced; }

    /**
     * @brief Get current Unix timestamp (UTC).
     */
    time_t getUtcTime() const { return _utcTime; }

    /**
     * @brief Get current local time (IST = UTC+5:30).
     */
    time_t getLocalTime() const;

    /**
     * @brief Break local time into components.
     */
    void getLocalTimeComponents(uint8_t& hour, uint8_t& minute, uint8_t& weekday);

    /**
     * @brief Force re-sync next tick.
     */
    void resetSync() { _synced = false; _pending = false; }

private:
    WiFiUDP _udp;
    bool    _synced;
    bool    _pending;
    time_t  _utcTime;
    time_t  _bootTime;     // millis() when _utcTime was captured
    unsigned long _requestStart;

    void _sendRequest();
    bool _parseResponse();
};

#endif // NTP_CLIENT_H
