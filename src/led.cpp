#include "led.h"

void LedController::begin() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);  // LED off by default (active-low assumption)
    _mode = OFF;
    _lastToggle = 0;
}

void LedController::setMode(BlinkMode mode) {
    if (_mode == mode) return;
    _mode = mode;
    updateInterval();
    // Reset so next tick applies immediately
    _lastToggle = 0;
}

void LedController::tick() {
    if (_mode == OFF) {
        digitalWrite(LED_PIN, LOW);
        return;
    }
    if (_mode == ON) {
        digitalWrite(LED_PIN, HIGH);
        return;
    }

    unsigned long now = millis();
    if (now - _lastToggle >= _interval) {
        _lastToggle = now;
        digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    }
}

void LedController::updateInterval() {
    switch (_mode) {
        case SLOW_BLINK: _interval = 500;  break;
        case FAST_BLINK: _interval = 100;  break;
        default:         _interval = 0;     break;
    }
}
