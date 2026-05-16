#include "ntp_client.h"
#include <WiFi.h>

// NTP server pool
#define NTP_SERVER "pool.ntp.org"

NtpClient::NtpClient() : _synced(false), _pending(false), _utcTime(0), _bootTime(0), _requestStart(0) {}

void NtpClient::request() {
    if (_pending) return;  // Already have a request in flight
    _pending = true;
    _requestStart = millis();
    _sendRequest();
}

void NtpClient::tick() {
    if (!_pending) return;

    // Check for timeout
    if (millis() - _requestStart > NTP_TIMEOUT_MS) {
        Serial.println(F("NTP: Timeout"));
        _pending = false;
        return;
    }

    // Check for response
    if (_udp.parsePacket() < NTP_PACKET_SIZE) return;

    if (_parseResponse()) {
        _synced = true;
        _bootTime = millis();  // Capture the uptime when this time was received
        _pending = false;
        Serial.printf("NTP: Time synced (UTC %lu)\n", (unsigned long)_utcTime);
    } else {
        _pending = false;
    }
}

time_t NtpClient::getLocalTime() const {
    if (!_synced) return 0;
    // Calculate current UTC = synced UTC + elapsed uptime
    unsigned long elapsed = (millis() - _bootTime) / 1000;
    return _utcTime + elapsed + NTP_IST_OFFSET;
}

void NtpClient::getLocalTimeComponents(uint8_t& hour, uint8_t& minute, uint8_t& weekday) {
    time_t t = getLocalTime();
    if (t == 0) {
        hour = 0; minute = 0; weekday = 0;
        return;
    }

    // days since epoch
    unsigned long days = t / 86400;
    unsigned long daySec = t % 86400;
    hour = (uint8_t)(daySec / 3600);
    minute = (uint8_t)((daySec % 3600) / 60);

    // Jan 1, 1970 = Thursday.
    // (days + 4) % 7 yields: 0=Sun, 1=Mon, 2=Tue, 3=Wed, 4=Thu, 5=Fri, 6=Sat
    // Map to scheduler's weekday: Mon=1, Tue=2, Wed=3, Thu=4, Fri=5, Sat=6, Sun=7
    // So: 0(Sun)→7, 1(Mon)→1, 2(Tue)→2, 3(Wed)→3, 4(Thu)→4, 5(Fri)→5, 6(Sat)→6
    uint8_t dow = (uint8_t)((days + 4) % 7);
    static const uint8_t wdMap[7] = {7, 1, 2, 3, 4, 5, 6};
    weekday = wdMap[dow];
}

void NtpClient::_sendRequest() {
    // Build NTP request packet
    uint8_t buf[NTP_PACKET_SIZE];
    memset(buf, 0, NTP_PACKET_SIZE);
    buf[0] = 0x1B;  // LI=0, VN=3 (NTP v3), Mode=3 (Client)

    // Send to NTP server
    if (!_udp.begin(NTP_DEFAULT_PORT)) {
        Serial.println(F("NTP: UDP begin failed"));
        _pending = false;
        return;
    }

    IPAddress addr;
    if (!WiFi.hostByName(NTP_SERVER, addr)) {
        Serial.println(F("NTP: DNS resolution failed"));
        _pending = false;
        _udp.stop();
        return;
    }

    if (!_udp.beginPacket(addr, NTP_DEFAULT_PORT)) {
        Serial.println(F("NTP: beginPacket failed"));
        _pending = false;
        _udp.stop();
        return;
    }
    _udp.write(buf, NTP_PACKET_SIZE);
    _udp.endPacket();

    Serial.printf("NTP: Request sent to %s (%d.%d.%d.%d)\n",
                  NTP_SERVER, addr[0], addr[1], addr[2], addr[3]);
}

bool NtpClient::_parseResponse() {
    uint8_t buf[NTP_PACKET_SIZE];
    int len = _udp.read(buf, NTP_PACKET_SIZE);
    _udp.stop();

    if (len < NTP_PACKET_SIZE) {
        Serial.printf("NTP: Short response (%d bytes)\n", len);
        return false;
    }

    // Check that it's a server response (mode bits)
    if ((buf[0] & 0x07) != 4) {
        Serial.println(F("NTP: Not a server response"));
        return false;
    }

    // Extract transmit timestamp (bytes 40-43)
    unsigned long secsSince1900 = 0;
    secsSince1900 |= (unsigned long)buf[40] << 24;
    secsSince1900 |= (unsigned long)buf[41] << 16;
    secsSince1900 |= (unsigned long)buf[42] << 8;
    secsSince1900 |= (unsigned long)buf[43];

    if (secsSince1900 == 0) {
        Serial.println(F("NTP: Zero timestamp"));
        return false;
    }

    // Convert from NTP epoch (Jan 1, 1900) to Unix epoch (Jan 1, 1970)
    // 70 years = 2208988800 seconds
    _utcTime = secsSince1900 - 2208988800UL;

    return true;
}
