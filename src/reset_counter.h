#ifndef RESET_COUNTER_H
#define RESET_COUNTER_H

#include <Arduino.h>

/**
 * @brief Power-cycle reset counter for headless factory reset.
 *
 * Each boot increments a flash counter. If it reaches the threshold (5),
 * the device should factory reset. The counter auto-clears after
 * RESET_CLEAR_MS (5s) of uptime, so only rapid power cycles trigger it.
 *
 * Usage in setup():
 *   1. call checkAndIncrement() — returns true if threshold reached
 *   2. if true → factory reset + reboot
 *   3. else → start a timer for RESET_CLEAR_MS, then call clear()
 */
class ResetCounter {
public:
    /**
     * @brief Read counter from flash, increment, save back.
     * @return true if counter >= RESET_THRESHOLD (factory reset needed).
     */
    bool checkAndIncrement();

    /**
     * @brief Reset counter to 0 in flash.
     */
    void clear();

    static constexpr uint8_t RESET_THRESHOLD = 5;
    static constexpr unsigned long RESET_CLEAR_MS = 5000;  // 5s uptime clears counter

private:
    struct CounterData {
        uint32_t magic;
        uint32_t count;
    };

    static constexpr uint32_t COUNTER_MAGIC = 0x52535452;  // "RSTR"
    static constexpr uint32_t FLASH_OFFSET  = 816 * 1024;  // 0xCC000
};

#endif // RESET_COUNTER_H
