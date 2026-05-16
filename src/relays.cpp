#include "relays.h"

void RelayController::begin() {
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        pinMode(RELAY_PINS[i], OUTPUT);
        digitalWrite(RELAY_PINS[i], RELAY_INACTIVE_STATE);
        _relays[i] = false;
    }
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
