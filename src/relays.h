#ifndef RELAYS_H
#define RELAYS_H

#include <Arduino.h>
#include "pins.h"

#define SWITCH_NAME_MAX_LEN 24
#define DEFAULT_SWITCH_NAMES {"Switch 1", "Switch 2", "Switch 3", "Switch 4"}

class RelayController {
public:
    void begin();

    void setRelay(uint8_t index, bool on);
    void setAll(bool on);
    void toggleAll();

    bool getRelay(uint8_t index) const;
    const bool* getAll() const;

    // Switch name management
    const char* getName(uint8_t index) const;
    void setName(uint8_t index, const String& name);
    void loadNames();
    void saveNames();

private:
    bool _relays[NUM_RELAYS] = { false };
    char _names[NUM_RELAYS][SWITCH_NAME_MAX_LEN];
};

#endif // RELAYS_H
