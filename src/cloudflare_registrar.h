#ifndef CLOUDFLARE_REGISTRAR_H
#define CLOUDFLARE_REGISTRAR_H

#include <Arduino.h>

/**
 * @brief Cloudflare Worker device registration.
 *
 * On WiFi connect + NTP sync, calls the /register endpoint
 * to store this device's local IP in Cloudflare KV.
 *
 * Retries on failure with exponential backoff.
 */
class CloudflareRegistrar {
public:
    CloudflareRegistrar();

    /**
     * @brief Set the Worker URL, tokens, and device ID.
     * Call once in setup().
     */
    void configure(const String& workerHost,
                   const String& writeToken,
                   const String& deviceId);

    /**
     * @brief Trigger registration if not already registered.
     * Call after NTP sync succeeds.
     */
    void registerDevice();

    /**
     * @brief Call in loop() — handles retry backoff.
     */
    void tick();

    /** Whether registration has succeeded at least once. */
    bool isRegistered() const { return _registered; }

    /** Whether a request is in flight or pending retry. */
    bool isPending() const { return _pending; }

private:
    String _workerHost;
    String _writeToken;
    String _deviceId;

    bool _registered = false;
    bool _pending    = false;

    // Retry state
    unsigned long _lastAttempt = 0;
    uint8_t       _retryCount  = 0;
    unsigned long _retryDelay  = 5000;  // starts at 5s

    static constexpr uint8_t  MAX_RETRIES      = 10;
    static constexpr unsigned long MAX_DELAY_MS = 300000;  // 5 min cap

    bool _doRequest();
};

#endif // CLOUDFLARE_REGISTRAR_H
