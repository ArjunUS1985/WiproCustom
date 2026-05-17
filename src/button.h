#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>
#include "pins.h"

enum ButtonEvent : uint8_t {
    BUTTON_NONE,
    BUTTON_SHORT_PRESS  // Short press (< 5s) → turn all off
};

class ButtonHandler {
public:
    /**
     * @brief Check button at boot for factory-reset hold.
     * Called early in setup() before LED/relay init.
     * If held 5s, glows LED for 5s to confirm, then returns true.
     * @return true if user held button for 5s → caller should factory reset & reboot.
     */
    bool checkBootFactoryReset();

    /**
     * @brief Initialize runtime button state.
     */
    void begin();

    /**
     * @brief Poll button state in loop().
     * @return ButtonEvent: NONE or SHORT_PRESS (tap while running → turn all off)
     */
    ButtonEvent poll();

private:
    enum State {
        IDLE,
        DEBOUNCE,
        PRESSED,
        RELEASED
    };

    State _state = IDLE;
    unsigned long _pressStart = 0;
    unsigned long _lastChange = 0;
};

#endif // BUTTON_H
