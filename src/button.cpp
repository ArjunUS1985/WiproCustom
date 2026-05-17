#include "button.h"

bool ButtonHandler::checkBootFactoryReset() {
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

    // Button held 5s at boot — glow LED for 5s to confirm factory reset
    Serial.println(F("Btn: 5s hold at boot — factory reset confirmed"));
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);   // Active-LOW: LOW = on
    delay(5000);
    digitalWrite(LED_PIN, HIGH);  // Off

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
            if (!reading) {
                // Short press — released before 5s hold
                _state = RELEASED;
                _lastChange = now;
                return BUTTON_SHORT_PRESS;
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
