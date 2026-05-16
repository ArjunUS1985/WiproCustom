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

    // Load/save schedules from flash
    bool load();
    void save();

    // CRUD
    int  addEvent(uint8_t relayIdx, bool turnOn, uint8_t hour, uint8_t minute, uint8_t days);
    bool updateEvent(uint8_t id, uint8_t relayIdx, bool turnOn, uint8_t hour, uint8_t minute, uint8_t days, bool enabled);
    bool removeEvent(uint8_t id);
    void clearAll();

    // Check for duplicate (same relay+hour+minute) — returns true if exists
    bool hasDuplicate(uint8_t relayIdx, uint8_t hour, uint8_t minute, int8_t excludeId = -1);

    // Call in loop() with current IST hour/minute/weekday
    // Schedules won't fire until timeSynced is set to true
    void tick(uint8_t hour, uint8_t minute, uint8_t weekday);

    // Mark time as synced/available
    void setTimeSynced(bool synced) { _timeSynced = synced; }
    bool isTimeSynced() const { return _timeSynced; }

    // Getters
    int getEventCount() const { return _count; }
    const ScheduleEvent* getEvents() const { return _events; }
    const ScheduleEvent* getEvent(uint8_t id) const;

    // Last known time (set by tick(), used by web portal for display)
    uint8_t getLastHour() const { return _lastHour; }
    uint8_t getLastMinute() const { return _lastMinute; }
    uint8_t getLastWeekday() const { return _lastWeekday; }

private:
    ScheduleEvent _events[MAX_SCHED_EVENTS];
    int _count;
    int _lastFiredMinute;  // Track which minute events were last checked
    bool _timeSynced;
    uint8_t _lastHour;
    uint8_t _lastMinute;
    uint8_t _lastWeekday;

    // Callback — set externally
    void (*_onEvent)(uint8_t relayIdx, bool turnOn);

public:
    void setCallback(void (*cb)(uint8_t relayIdx, bool turnOn)) { _onEvent = cb; }
};

#endif // SCHEDULER_H
