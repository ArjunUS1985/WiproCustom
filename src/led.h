#ifndef LED_H
#define LED_H

#include <Arduino.h>
#include "pins.h"

class LedController {
public:
    enum BlinkMode {
        OFF,
        SLOW_BLINK,   // WiFi connecting / AP mode
        FAST_BLINK,   // OTA in progress
        ON             // Steady on
    };

    void begin();
    void setMode(BlinkMode mode);
    void tick();  // Call in loop() for non-blocking blink

private:
    BlinkMode _mode = OFF;
    unsigned long _lastToggle = 0;
    unsigned long _interval = 0;

    void updateInterval();
};

#endif // LED_H
