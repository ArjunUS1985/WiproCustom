#include "settings.h"
#include <Flash.h>

#define SETTINGS_MAGIC 0x4F424B31  // "OBK1"

Settings::Settings() : _valid(false) {
    memset(&_data, 0, sizeof(_data));
}

uint32_t Settings::calcCrc() const {
    uint32_t crc = 0;
    for (int i = 0; i < SSID_MAX_LEN; i++) {
        crc = (crc << 1) ^ _data.ssid[i];
    }
    for (int i = 0; i < PASS_MAX_LEN; i++) {
        crc = (crc << 1) ^ _data.pass[i];
    }
    return crc;
}

bool Settings::load() {
    uint32_t flashSize = Flash.getSize();
    if (flashSize < SETTINGS_FLASH_OFFSET + sizeof(_data)) {
        Serial.println(F("Settings: Flash too small!"));
        return false;
    }

    if (!Flash.readBlock(SETTINGS_FLASH_OFFSET, (uint8_t*)&_data, sizeof(_data))) {
        Serial.println(F("Settings: Read failed"));
        return false;
    }

    if (_data.magic != SETTINGS_MAGIC) {
        Serial.println(F("Settings: No saved data (bad magic)"));
        return false;
    }

    // Temporarily zero out CRC to validate
    uint32_t savedCrc = _data.crc;
    _data.crc = 0;
    uint32_t computedCrc = calcCrc();
    _data.crc = savedCrc;

    if (savedCrc != computedCrc) {
        Serial.println(F("Settings: CRC mismatch"));
        return false;
    }

    _valid = true;
    Serial.print(F("Settings: Loaded SSID=\""));
    Serial.print(_data.ssid);
    Serial.println(F("\""));
    return true;
}

void Settings::save(const String& ssid, const String& pass) {
    uint32_t flashSize = Flash.getSize();
    if (flashSize < SETTINGS_FLASH_OFFSET + sizeof(_data)) {
        Serial.println(F("Settings: Flash too small to save!"));
        return;
    }

    SettingsData newData;
    memset(&newData, 0, sizeof(newData));
    newData.magic = SETTINGS_MAGIC;
    newData.crc   = 0;
    strncpy(newData.ssid, ssid.c_str(), SSID_MAX_LEN - 1);
    newData.ssid[SSID_MAX_LEN - 1] = '\0';
    strncpy(newData.pass, pass.c_str(), PASS_MAX_LEN - 1);
    newData.pass[PASS_MAX_LEN - 1] = '\0';

    // Compute CRC (crc field must be 0 during calculation)
    newData.crc = 0;
    uint32_t tempCrc = 0;
    for (int i = 0; i < SSID_MAX_LEN; i++) {
        tempCrc = (tempCrc << 1) ^ newData.ssid[i];
    }
    for (int i = 0; i < PASS_MAX_LEN; i++) {
        tempCrc = (tempCrc << 1) ^ newData.pass[i];
    }
    newData.crc = tempCrc;

    Serial.println(F("Settings: Erasing sector..."));
    if (!Flash.eraseSector(SETTINGS_FLASH_OFFSET)) {
        Serial.println(F("Settings: Erase failed!"));
        return;
    }

    Serial.println(F("Settings: Writing data..."));
    if (!Flash.writeBlock(SETTINGS_FLASH_OFFSET, (const uint8_t*)&newData, sizeof(newData))) {
        Serial.println(F("Settings: Write failed!"));
        return;
    }

    // Verify by reading back
    SettingsData verify;
    Flash.readBlock(SETTINGS_FLASH_OFFSET, (uint8_t*)&verify, sizeof(verify));
    if (verify.magic != SETTINGS_MAGIC) {
        Serial.println(F("Settings: Write verify FAILED!"));
        return;
    }

    memcpy(&_data, &newData, sizeof(_data));
    _valid = true;
    Serial.println(F("Settings: Saved successfully"));
}

void Settings::clear() {
    Serial.println(F("Settings: Clearing..."));
    Flash.eraseSector(SETTINGS_FLASH_OFFSET);
    memset(&_data, 0, sizeof(_data));
    _valid = false;
    Serial.println(F("Settings: Cleared"));
}
