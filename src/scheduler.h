#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <Arduino.h>
#include "pins.h"

// Maximum schedule events
#define MAX_SCHED_EVENTS 32

// Day bitmask constants
#define DAY_MON   0x01
#define DAY_TUE   0x02
#define DAY_WED   0x04
#define DAY_THU   0x08
#define DAY_FRI   0x10
#define DAY_SAT   0x20
#define DAY_SUN   0x40
#define DAY_ALL   0x7F
#define DAY_WEEKDAYS (DAY_MON|DAY_TUE|DAY_WED|DAY_THU|DAY_FRI)
#define DAY_WEEKENDS (DAY_SAT|DAY_SUN)

struct ScheduleEvent {
    uint8_t  id;          // unique event ID
    uint8_t  relayIdx;    // 0-3
    bool     turnOn;      // true=turn on, false=turn off
    uint8_t  hour;        // 0-23
    uint8_t  minute;      // 0-59
    uint8_t  days;        // bitmask: bit0=Mon ... bit6=Sun
    bool     enabled;
};

class Scheduler {
public:
    Scheduler();

    void begin();

    // Load/save schedules from LittleFS
    bool load();
    void save();

    // CRUD
    int  addEvent(uint8_t relayIdx, bool turnOn, uint8_t hour, uint8_t minute, uint8_t days);
    bool updateEvent(uint8_t id, uint8_t relayIdx, bool turnOn, uint8_t hour, uint8_t minute, uint8_t days, bool enabled);
    bool removeEvent(uint8_t id);
    void clearAll();

    // Check for duplicate (same relay+hour+minute) — returns true if exists
    bool hasDuplicate(uint8_t relayIdx, uint8_t hour, uint8_t minute, int8_t excludeId = -1);

    // Call in loop() — checks if any event should fire
    void tick(unsigned long now);

    // Getters
    int getEventCount() const { return _count; }
    const ScheduleEvent* getEvents() const { return _events; }

    // Get event by id, returns nullptr if not found
    const ScheduleEvent* getEvent(uint8_t id) const;

private:
    ScheduleEvent _events[MAX_SCHED_EVENTS];
    int _count;
    int _lastMinute;    // Track last checked minute to avoid re-firing
    unsigned long _lastTickMs;

    // Callback — set externally
    void (*_onEvent)(uint8_t relayIdx, bool turnOn);

public:
    void setCallback(void (*cb)(uint8_t relayIdx, bool turnOn)) { _onEvent = cb; }
};

#endif // SCHEDULER_H
