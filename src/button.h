#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>
#include "pins.h"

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
     * @brief Poll button state in loop(). Returns true when a toggle press is detected.
     */
    bool poll();

private:
    enum State {
        IDLE,
        DEBOUNCE,
        PRESSED,
        RELEASED
    };

    State _state = IDLE;
    unsigned long _lastChange = 0;
};

#endif // BUTTON_H
