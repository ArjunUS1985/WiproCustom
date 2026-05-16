#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>
#include "pins.h"

enum ButtonEvent : uint8_t {
    BUTTON_NONE,
    BUTTON_LONG_HOLD  // Held for 5s+ → reboot
};

class ButtonHandler {
public:
    /**
     * @brief Check button at boot for AP-reset hold.
     * Called early in setup().
     * @return true if user held button for 5s → caller should clear WiFi & reboot.
     */
    bool checkBootApReset();

    /**
     * @brief Initialize runtime button state.
     */
    void begin();

    /**
     * @brief Poll button state in loop().
     * @return ButtonEvent: NONE or LONG_HOLD (held 5s+ → reboot)
     */
    ButtonEvent poll();

private:
    enum State {
        IDLE,
        DEBOUNCE,
        PRESSED,       // Waiting for 5s hold
        RELEASED
    };

    State _state = IDLE;
    unsigned long _pressStart = 0;
    unsigned long _lastChange = 0;
};

#endif // BUTTON_H
