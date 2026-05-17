#ifndef RELAYS_H
#define RELAYS_H

#include <Arduino.h>
#include "pins.h"

#define SWITCH_NAME_MAX_LEN 24
#define DEFAULT_SWITCH_NAMES {"Switch 1", "Switch 2", "Switch 3", "Switch 4"}

// Power-on behavior per channel
enum PowerOnBehavior : uint8_t {
    POWER_ON_OFF       = 0,   // Always off after power-up
    POWER_ON_ON        = 1,   // Always on after power-up
    POWER_ON_LAST      = 2    // Restore previous state
};

class RelayController {
public:
    void begin();

    void setRelay(uint8_t index, bool on);
    void setAll(bool on);
    void toggleAll();

    bool getRelay(uint8_t index) const;
    const bool* getAll() const;
    bool anyOn() const;

    // Switch name management
    const char* getName(uint8_t index) const;
    void setName(uint8_t index, const String& name);
    void loadNames();
    void saveNames();

    // Power-on behavior
    PowerOnBehavior getPowerOn(uint8_t index) const;
    void setPowerOn(uint8_t index, PowerOnBehavior behavior);
    void loadPowerOn();
    void savePowerOn();

    // Save last known state (for LAST restore)
    void flushState();

    // Call in loop() — debounced flash write
    void tickFlush();

    // Apply power-on behavior (call after time sync)
    void applyPowerOnBehavior();

    // Factory reset — erase saved config from flash
    void clearConfig();

private:
    bool _relays[NUM_RELAYS] = { false };
    char _names[NUM_RELAYS][SWITCH_NAME_MAX_LEN];
    PowerOnBehavior _powerOn[NUM_RELAYS];
    bool _behaviorApplied;

    // Debounced flash persistence
    bool _dirty = false;
    unsigned long _lastChangeMs = 0;
    void _doFlush();
};

#endif // RELAYS_H
