#include "scheduler.h"
#include <Flash.h>

// Schedule events stored in flash at 800KB offset
#define SCHED_FLASH_OFFSET (800 * 1024)  // 0xC8000
#define SCHED_MAGIC 0x53434831  // "SCH1"

// Static buffer for flash I/O — avoids heap fragmentation
#define SCHED_HDR_SIZE  (sizeof(uint32_t) * 2 + sizeof(uint8_t))
#define SCHED_MAX_BUF   (SCHED_HDR_SIZE + MAX_SCHED_EVENTS * sizeof(ScheduleEvent))
static uint8_t _schedFlashBuf[SCHED_MAX_BUF];

Scheduler::Scheduler() : _count(0), _lastFiredMinute(-1), _timeSynced(false),
    _lastHour(0), _lastMinute(0), _lastWeekday(0), _onEvent(nullptr) {
    memset(_events, 0, sizeof(_events));
}

void Scheduler::begin() {
    load();
}

bool Scheduler::load() {
    if (Flash.getSize() < SCHED_FLASH_OFFSET + sizeof(uint32_t) * 2 + sizeof(uint8_t) + MAX_SCHED_EVENTS * sizeof(ScheduleEvent)) {
        return false;
    }

    // Read header + count prefix
    uint8_t hdr[sizeof(uint32_t) * 2 + sizeof(uint8_t)];
    if (!Flash.readBlock(SCHED_FLASH_OFFSET, hdr, sizeof(hdr))) {
        Serial.println(F("Sched: Read failed"));
        return false;
    }

    uint32_t magic;
    memcpy(&magic, hdr, sizeof(magic));
    if (magic != SCHED_MAGIC) {
        Serial.println(F("Sched: No saved data"));
        return false;
    }

    _count = hdr[sizeof(uint32_t) * 2];
    if (_count > MAX_SCHED_EVENTS) _count = MAX_SCHED_EVENTS;

    if (_count > 0) {
        size_t dataSize = _count * sizeof(ScheduleEvent);
        uint8_t* data = _schedFlashBuf + sizeof(hdr);
        Flash.readBlock(SCHED_FLASH_OFFSET + sizeof(hdr), data, dataSize);
        memcpy(_events, data, dataSize);
    }

    Serial.printf("Sched: Loaded %d events\n", _count);
    return true;
}

void Scheduler::save() {
    uint8_t hdr[sizeof(uint32_t) * 2 + sizeof(uint8_t)];
    uint32_t magic = SCHED_MAGIC;
    uint32_t crc = 0;
    memcpy(hdr, &magic, sizeof(magic));
    memcpy(hdr + sizeof(uint32_t), &crc, sizeof(crc));
    hdr[sizeof(uint32_t) * 2] = (uint8_t)_count;

    size_t dataSize = _count * sizeof(ScheduleEvent);
    size_t totalSize = sizeof(hdr) + dataSize;

    uint8_t* buf = _schedFlashBuf;
    if (sizeof(_schedFlashBuf) < totalSize) {
        Serial.println(F("Sched: buffer overflow"));
        return;
    }

    memcpy(buf, hdr, sizeof(hdr));
    memcpy(buf + sizeof(hdr), _events, dataSize);

    Flash.eraseSector(SCHED_FLASH_OFFSET);
    Flash.writeBlock(SCHED_FLASH_OFFSET, buf, totalSize);

    Serial.printf("Sched: Saved %d events\n", _count);
}

int Scheduler::addEvent(uint8_t relayIdx, bool turnOn, uint8_t hour, uint8_t minute, uint8_t days) {
    if (_count >= MAX_SCHED_EVENTS) return -1;
    if (hasDuplicate(relayIdx, hour, minute)) return -2;

    ScheduleEvent& ev = _events[_count];
    ev.id = _count;  // Simple sequential ID
    // Find a unique ID
    for (uint8_t tryId = 0; tryId < 255; tryId++) {
        bool taken = false;
        for (int i = 0; i < _count; i++) {
            if (_events[i].id == tryId) { taken = true; break; }
        }
        if (!taken) { ev.id = tryId; break; }
    }

    ev.relayIdx = relayIdx;
    ev.turnOn   = turnOn;
    ev.hour     = hour;
    ev.minute   = minute;
    ev.days     = days;
    ev.enabled  = true;

    _count++;
    save();
    return ev.id;
}

bool Scheduler::updateEvent(uint8_t id, uint8_t relayIdx, bool turnOn, uint8_t hour, uint8_t minute, uint8_t days, bool enabled) {
    for (int i = 0; i < _count; i++) {
        if (_events[i].id == id) {
            _events[i].relayIdx = relayIdx;
            _events[i].turnOn   = turnOn;
            _events[i].hour     = hour;
            _events[i].minute   = minute;
            _events[i].days     = days;
            _events[i].enabled  = enabled;
            save();
            return true;
        }
    }
    return false;
}

bool Scheduler::removeEvent(uint8_t id) {
    for (int i = 0; i < _count; i++) {
        if (_events[i].id == id) {
            // Shift remaining events
            for (int j = i; j < _count - 1; j++) {
                _events[j] = _events[j + 1];
            }
            _count--;
            save();
            return true;
        }
    }
    return false;
}

void Scheduler::clearAll() {
    _count = 0;
    save();
}

bool Scheduler::hasDuplicate(uint8_t relayIdx, uint8_t hour, uint8_t minute, int8_t excludeId) {
    for (int i = 0; i < _count; i++) {
        if (excludeId >= 0 && _events[i].id == (uint8_t)excludeId) continue;
        if (_events[i].relayIdx == relayIdx &&
            _events[i].hour == hour &&
            _events[i].minute == minute) {
            return true;
        }
    }
    return false;
}

const ScheduleEvent* Scheduler::getEvent(uint8_t id) const {
    for (int i = 0; i < _count; i++) {
        if (_events[i].id == id) return &_events[i];
    }
    return nullptr;
}

void Scheduler::tick(uint8_t hour, uint8_t minute, uint8_t weekday) {
    // Store last known time for display
    _lastHour = hour;
    _lastMinute = minute;
    _lastWeekday = weekday;

    if (!_onEvent || !_timeSynced) return;

    // Calculate the minute-of-day as a unique ID for this minute
    int currentMinute = hour * 60 + minute;

    // Only fire once per minute
    if (currentMinute == _lastFiredMinute) return;
    _lastFiredMinute = currentMinute;

    // Check each event
    for (int i = 0; i < _count; i++) {
        const ScheduleEvent& ev = _events[i];
        if (!ev.enabled) continue;
        if (ev.hour != hour || ev.minute != minute) continue;

        // Check if today matches (weekday is 1=Mon...7=Sun, bitmask bit0=Mon...bit6=Sun)
        uint8_t dayBit = (1 << (weekday - 1));
        if (!(ev.days & dayBit)) continue;

        // Fire!
        _onEvent(ev.relayIdx, ev.turnOn);
    }
}
