#include "button.h"

bool ButtonHandler::checkBootApReset() {
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    // If button not pressed at boot, return false
    if (digitalRead(BUTTON_PIN) != LOW) {
        return false;
    }

    // Button IS pressed — wait 5 seconds to confirm long-hold
    unsigned long start = millis();
    while (millis() - start < BOOT_AP_HOLD_MS) {
        delay(50);
        if (digitalRead(BUTTON_PIN) != LOW) {
            // Released too early — normal boot
            return false;
        }
    }

    // Still held after 5 seconds — trigger AP reset
    return true;
}

void ButtonHandler::begin() {
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    _state = IDLE;
    _lastChange = 0;
}

bool ButtonHandler::poll() {
    bool reading = (digitalRead(BUTTON_PIN) == LOW);
    unsigned long now = millis();

    switch (_state) {
        case IDLE:
            if (reading) {
                _state = DEBOUNCE;
                _lastChange = now;
            }
            break;

        case DEBOUNCE:
            if (!reading) {
                // Noise / bounce, go back
                _state = IDLE;
            } else if (now - _lastChange >= BUTTON_DEBOUNCE_MS) {
                // Stable press confirmed
                _state = PRESSED;
                _lastChange = now;
                return true;  // Trigger toggle
            }
            break;

        case PRESSED:
            // Wait for release
            if (!reading) {
                _state = RELEASED;
                _lastChange = now;
            }
            break;

        case RELEASED:
            if (reading) {
                // Re-press before debounce expired — reset
                _state = DEBOUNCE;
                _lastChange = now;
            } else if (now - _lastChange >= BUTTON_DEBOUNCE_MS) {
                // Fully released
                _state = IDLE;
            }
            break;
    }

    return false;
}
