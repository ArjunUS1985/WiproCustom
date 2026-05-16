#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>

// WiFi credentials stored in the user-accessible flash area.
// Offset at 768KB (0xC0000) — safely past firmware (~520KB + 68KB base)
// and well before end-of-flash system data on 1MB+ chips.
#define SETTINGS_FLASH_OFFSET  (768 * 1024)  // 0xC0000
#define SSID_MAX_LEN           64
#define PASS_MAX_LEN           64

struct SettingsData {
    uint32_t magic;          // validation marker
    uint32_t crc;            // checksum of ssid+pass
    char     ssid[SSID_MAX_LEN];
    char     pass[PASS_MAX_LEN];
};

class Settings {
public:
    Settings();

    bool load();
    void save(const String& ssid, const String& pass);
    void clear();

    const char* getSsid() const { return _data.ssid; }
    const char* getPass() const { return _data.pass; }
    bool        isValid() const { return _valid; }

private:
    SettingsData _data;
    bool         _valid;

    uint32_t calcCrc() const;
};

#endif // SETTINGS_H
