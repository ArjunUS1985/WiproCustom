#ifndef RELAYS_H
#define RELAYS_H

#include <Arduino.h>
#include "pins.h"

class RelayController {
public:
    void begin();

    void setRelay(uint8_t index, bool on);
    void setAll(bool on);
    void toggleAll();

    bool getRelay(uint8_t index) const;
    const bool* getAll() const;

private:
    bool _relays[NUM_RELAYS] = { false };
};

#endif // RELAYS_H
