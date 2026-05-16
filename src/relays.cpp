#include "relays.h"
#include <Flash.h>

// Switch names stored in flash at 784KB offset (past Settings at 768KB)
#define SWITCH_NAMES_FLASH_OFFSET (784 * 1024)  // 0xC4000
#define SWITCH_NAMES_MAGIC 0x53574E31  // "SWN1"

void RelayController::begin() {
    // Set default names
    const char* defaults[] = DEFAULT_SWITCH_NAMES;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        pinMode(RELAY_PINS[i], OUTPUT);
        digitalWrite(RELAY_PINS[i], RELAY_INACTIVE_STATE);
        _relays[i] = false;
        strncpy(_names[i], defaults[i], SWITCH_NAME_MAX_LEN - 1);
        _names[i][SWITCH_NAME_MAX_LEN - 1] = '\0';
    }
    loadNames();
}

void RelayController::setRelay(uint8_t index, bool on) {
    if (index >= NUM_RELAYS) return;
    _relays[index] = on;
    digitalWrite(RELAY_PINS[index], on ? RELAY_ACTIVE_STATE : RELAY_INACTIVE_STATE);
}

void RelayController::setAll(bool on) {
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        setRelay(i, on);
    }
}

void RelayController::toggleAll() {
    // Toggle based on current state: if any relay is on, turn all off, and vice versa
    bool anyOn = false;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        if (_relays[i]) {
            anyOn = true;
            break;
        }
    }
    setAll(!anyOn);
}

bool RelayController::getRelay(uint8_t index) const {
    if (index >= NUM_RELAYS) return false;
    return _relays[index];
}

const bool* RelayController::getAll() const {
    return _relays;
}

const char* RelayController::getName(uint8_t index) const {
    if (index >= NUM_RELAYS) return "";
    return _names[index];
}

void RelayController::setName(uint8_t index, const String& name) {
    if (index >= NUM_RELAYS) return;
    strncpy(_names[index], name.c_str(), SWITCH_NAME_MAX_LEN - 1);
    _names[index][SWITCH_NAME_MAX_LEN - 1] = '\0';
    saveNames();
}

void RelayController::loadNames() {
    if (Flash.getSize() < SWITCH_NAMES_FLASH_OFFSET + sizeof(uint32_t) * 2 + NUM_RELAYS * SWITCH_NAME_MAX_LEN) {
        return;
    }

    // Read magic + data
    uint8_t buf[sizeof(uint32_t) * 2 + NUM_RELAYS * SWITCH_NAME_MAX_LEN];
    if (!Flash.readBlock(SWITCH_NAMES_FLASH_OFFSET, buf, sizeof(buf))) {
        Serial.println(F("Names: Read failed"));
        return;
    }

    uint32_t magic;
    memcpy(&magic, buf, sizeof(magic));
    if (magic != SWITCH_NAMES_MAGIC) {
        Serial.println(F("Names: No saved data"));
        return;
    }

    // Copy names from buffer (after magic + crc)
    uint32_t offset = sizeof(uint32_t) * 2;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        memcpy(_names[i], buf + offset, SWITCH_NAME_MAX_LEN - 1);
        _names[i][SWITCH_NAME_MAX_LEN - 1] = '\0';
        offset += SWITCH_NAME_MAX_LEN - 1;
    }
    Serial.println(F("Names: Loaded"));
}

void RelayController::saveNames() {
    uint8_t buf[sizeof(uint32_t) * 2 + NUM_RELAYS * SWITCH_NAME_MAX_LEN];
    memset(buf, 0, sizeof(buf));

    // Magic
    uint32_t magic = SWITCH_NAMES_MAGIC;
    memcpy(buf, &magic, sizeof(magic));
    // CRC (simple placeholder, not used for names)
    uint32_t crc = 0;
    memcpy(buf + sizeof(uint32_t), &crc, sizeof(crc));

    // Copy names
    uint32_t offset = sizeof(uint32_t) * 2;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        memcpy(buf + offset, _names[i], SWITCH_NAME_MAX_LEN - 1);
        offset += SWITCH_NAME_MAX_LEN - 1;
    }

    Flash.eraseSector(SWITCH_NAMES_FLASH_OFFSET);
    Flash.writeBlock(SWITCH_NAMES_FLASH_OFFSET, buf, sizeof(buf));
    Serial.println(F("Names: Saved"));
}
