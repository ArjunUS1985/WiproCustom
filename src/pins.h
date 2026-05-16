#ifndef PINS_H
#define PINS_H

#include <Arduino.h>

// ============================================================
// BK7231T Pin Definitions — Power Strip
// ============================================================
// Pin-out:
//   P26 (PWM5)  → Relay 1
//   P14 (N/A)   → Relay 2
//   P7  (PWM1)  → Relay 3
//   P6  (PWM0)  → Relay 4
//   P10 (RXD1)  → LED (keep LOW / blink for status)
//   P1  (RXD2)  → Button (INPUT_PULLUP, press = LOW)
// ============================================================

// --- Relay Pins ---
#define RELAY1_PIN         26   // P26 / PWM5
#define RELAY2_PIN         14   // P14
#define RELAY3_PIN         7    // P7  / PWM1
#define RELAY4_PIN         6    // P6  / PWM0

#define NUM_RELAYS         4

// Active-HIGH relays (HIGH = ON). Change to LOW if your
// relay module is active-LOW.
#define RELAY_ACTIVE_STATE HIGH
#define RELAY_INACTIVE_STATE (!RELAY_ACTIVE_STATE)

// Pin order must match relay index (0 = Relay 1, etc.)
static const uint8_t RELAY_PINS[NUM_RELAYS] = {
    RELAY1_PIN,
    RELAY2_PIN,
    RELAY3_PIN,
    RELAY4_PIN
};

// --- LED Pin ---
#define LED_PIN            10   // P10 / RXD1

// --- Button Pin ---
#define BUTTON_PIN         1    // P1  / RXD2

// --- Timing Constants ---
#define BOOT_AP_HOLD_MS    5000 // ms the button must be held at boot to enter AP reset
#define BUTTON_DEBOUNCE_MS 50   // debounce window for runtime presses

#endif // PINS_H
