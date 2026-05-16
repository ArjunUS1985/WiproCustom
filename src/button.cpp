#include "button.h"

bool ButtonHandler::checkBootApReset() {
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    if (digitalRead(BUTTON_PIN) != LOW) {
        return false;
    }

    unsigned long start = millis();
    while (millis() - start < BOOT_AP_HOLD_MS) {
        delay(50);
        if (digitalRead(BUTTON_PIN) != LOW) {
            return false;
        }
    }

    return true;
}

void ButtonHandler::begin() {
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    _state = IDLE;
    _pressStart = 0;
    _lastChange = 0;
}

ButtonEvent ButtonHandler::poll() {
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
                _state = IDLE;
            } else if (now - _lastChange >= BUTTON_DEBOUNCE_MS) {
                _state = PRESSED;
                _pressStart = now;
            }
            break;

        case PRESSED:
            if (now - _pressStart >= BOOT_AP_HOLD_MS) {
                _state = RELEASED;
                _lastChange = now;
                Serial.println(F("Btn: Long hold — reboot"));
                return BUTTON_LONG_HOLD;
            }
            if (!reading) {
                _state = RELEASED;
                _lastChange = now;
            }
            break;

        case RELEASED:
            if (reading) {
                _state = DEBOUNCE;
                _lastChange = now;
            } else if (now - _lastChange >= BUTTON_DEBOUNCE_MS) {
                _state = IDLE;
            }
            break;
    }

    return BUTTON_NONE;
}
