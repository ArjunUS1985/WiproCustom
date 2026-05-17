#include "relays.h"
#include <Flash.h>

// Switch names + power-on behavior stored together in flash
// Format: magic(4) + crc(4) + names(4*23) + powerOn(4) + lastState(4) = 108 bytes
#define RELAY_CFG_FLASH_OFFSET (784 * 1024)  // 0xC4000
#define RELAY_CFG_MAGIC 0x524C5931  // "RLY1"
#define RELAY_CFG_BUF_SIZE (sizeof(uint32_t) * 2 + NUM_RELAYS * (SWITCH_NAME_MAX_LEN - 1) + NUM_RELAYS + NUM_RELAYS)

void RelayController::begin() {
    const char* defaults[] = DEFAULT_SWITCH_NAMES;
    _behaviorApplied = false;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        pinMode(RELAY_PINS[i], OUTPUT);
        digitalWrite(RELAY_PINS[i], RELAY_INACTIVE_STATE);
        _relays[i] = false;
        strncpy(_names[i], defaults[i], SWITCH_NAME_MAX_LEN - 1);
        _names[i][SWITCH_NAME_MAX_LEN - 1] = '\0';
        _powerOn[i] = POWER_ON_LAST;
    }
    loadNames();
    loadPowerOn();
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
    bool anyOn = false;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        if (_relays[i]) { anyOn = true; break; }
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

bool RelayController::anyOn() const {
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        if (_relays[i]) return true;
    }
    return false;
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

// --- Power-on behavior ---

PowerOnBehavior RelayController::getPowerOn(uint8_t index) const {
    if (index >= NUM_RELAYS) return POWER_ON_OFF;
    return _powerOn[index];
}

void RelayController::setPowerOn(uint8_t index, PowerOnBehavior behavior) {
    if (index >= NUM_RELAYS) return;
    _powerOn[index] = behavior;
    savePowerOn();
}

void RelayController::applyPowerOnBehavior() {
    if (_behaviorApplied) return;
    _behaviorApplied = true;
    Serial.println(F("Relays: Applying power-on behavior..."));

    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        bool targetState;
        switch (_powerOn[i]) {
            case POWER_ON_ON:
                targetState = true;
                break;
            case POWER_ON_LAST:
                // Restore from flash (loaded into _relays during loadPowerOn)
                targetState = _relays[i];
                break;
            case POWER_ON_OFF:
            default:
                targetState = false;
                break;
        }
        setRelay(i, targetState);
        Serial.printf("  Ch %d: %s\n", i + 1, targetState ? "ON" : "OFF");
    }
}

void RelayController::flushState() {
    // Save current relay states to flash (for LAST restore)
    size_t dataSize = sizeof(uint32_t) * 2 + NUM_RELAYS * (SWITCH_NAME_MAX_LEN - 1) + NUM_RELAYS + NUM_RELAYS;
    if (Flash.getSize() < RELAY_CFG_FLASH_OFFSET + dataSize) return;

    uint8_t* buf = (uint8_t*)malloc(dataSize);
    if (!buf) return;
    memset(buf, 0, dataSize);

    uint32_t magic = RELAY_CFG_MAGIC;
    uint32_t crc = 0;
    memcpy(buf, &magic, sizeof(magic));
    memcpy(buf + sizeof(uint32_t), &crc, sizeof(crc));

    uint32_t offset = sizeof(uint32_t) * 2;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        memcpy(buf + offset, _names[i], SWITCH_NAME_MAX_LEN - 1);
        offset += SWITCH_NAME_MAX_LEN - 1;
    }
    // Power-on behaviors
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        buf[offset++] = (uint8_t)_powerOn[i];
    }
    // Last state
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        buf[offset++] = _relays[i] ? 1 : 0;
    }

    Flash.eraseSector(RELAY_CFG_FLASH_OFFSET);
    Flash.writeBlock(RELAY_CFG_FLASH_OFFSET, buf, dataSize);
    free(buf);
}

void RelayController::loadNames() {
    if (Flash.getSize() < RELAY_CFG_FLASH_OFFSET + RELAY_CFG_BUF_SIZE) return;

    uint8_t* buf = (uint8_t*)malloc(RELAY_CFG_BUF_SIZE);
    if (!buf) return;

    if (!Flash.readBlock(RELAY_CFG_FLASH_OFFSET, buf, RELAY_CFG_BUF_SIZE)) {
        Serial.println(F("Relay: Read failed"));
        free(buf);
        return;
    }

    uint32_t magic;
    memcpy(&magic, buf, sizeof(magic));
    if (magic != RELAY_CFG_MAGIC) {
        Serial.println(F("Relay: No saved data"));
        free(buf);
        return;
    }

    uint32_t offset = sizeof(uint32_t) * 2;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        memcpy(_names[i], buf + offset, SWITCH_NAME_MAX_LEN - 1);
        _names[i][SWITCH_NAME_MAX_LEN - 1] = '\0';
        offset += SWITCH_NAME_MAX_LEN - 1;
    }
    Serial.println(F("Relay: Names loaded"));
    free(buf);
}

void RelayController::saveNames() {
    size_t dataSize = RELAY_CFG_BUF_SIZE;
    uint8_t* buf = (uint8_t*)malloc(dataSize);
    if (!buf) return;
    memset(buf, 0, dataSize);

    uint32_t magic = RELAY_CFG_MAGIC;
    uint32_t crc = 0;
    memcpy(buf, &magic, sizeof(magic));
    memcpy(buf + sizeof(uint32_t), &crc, sizeof(crc));

    uint32_t offset = sizeof(uint32_t) * 2;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        memcpy(buf + offset, _names[i], SWITCH_NAME_MAX_LEN - 1);
        offset += SWITCH_NAME_MAX_LEN - 1;
    }
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        buf[offset++] = (uint8_t)_powerOn[i];
    }
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        buf[offset++] = _relays[i] ? 1 : 0;
    }

    Flash.eraseSector(RELAY_CFG_FLASH_OFFSET);
    Flash.writeBlock(RELAY_CFG_FLASH_OFFSET, buf, dataSize);
    free(buf);
    Serial.println(F("Relay: Saved"));
}

void RelayController::loadPowerOn() {
    if (Flash.getSize() < RELAY_CFG_FLASH_OFFSET + RELAY_CFG_BUF_SIZE) return;

    uint8_t* buf = (uint8_t*)malloc(RELAY_CFG_BUF_SIZE);
    if (!buf) return;

    if (!Flash.readBlock(RELAY_CFG_FLASH_OFFSET, buf, RELAY_CFG_BUF_SIZE)) {
        free(buf);
        return;
    }

    uint32_t magic;
    memcpy(&magic, buf, sizeof(magic));
    if (magic != RELAY_CFG_MAGIC) {
        free(buf);
        return;
    }

    uint32_t offset = sizeof(uint32_t) * 2 + NUM_RELAYS * (SWITCH_NAME_MAX_LEN - 1);
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        _powerOn[i] = (PowerOnBehavior)buf[offset++];
    }
    // Load last state as initial relay state (used by POWER_ON_LAST)
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        _relays[i] = buf[offset++] ? true : false;
    }
    Serial.println(F("Relay: Power-on & state loaded"));
    free(buf);
}

void RelayController::savePowerOn() {
    saveNames();  // saves everything together
}

void RelayController::clearConfig() {
    Serial.println(F("Relay: Erasing saved config..."));
    Flash.eraseSector(RELAY_CFG_FLASH_OFFSET);
    // Reset in-memory state to defaults
    const char* defaults[] = DEFAULT_SWITCH_NAMES;
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        _relays[i] = false;
        digitalWrite(RELAY_PINS[i], RELAY_INACTIVE_STATE);
        strncpy(_names[i], defaults[i], SWITCH_NAME_MAX_LEN - 1);
        _names[i][SWITCH_NAME_MAX_LEN - 1] = '\0';
        _powerOn[i] = POWER_ON_LAST;
    }
    Serial.println(F("Relay: Config cleared — defaults restored"));
}
