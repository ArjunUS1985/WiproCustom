#include <Arduino.h>
#include <WiFi.h>

#include "pins.h"
#include "relays.h"
#include "led.h"
#include "button.h"
#include "wifi_setup.h"
#include "web_portal.h"
#include "scheduler.h"
#include "ntp_client.h"
#include "cloudflare_registrar.h"
#include "reset_counter.h"

// --- Global instances ---
RelayController relays;
LedController   led;
ButtonHandler   button;
WifiManager     wifi;
Scheduler       scheduler;
NtpClient            ntp;
CloudflareRegistrar cfReg;
ResetCounter        resetCounter;
WebPortal*           portal = nullptr;

// Track when to retry NTP sync
static unsigned long lastNtpRetry = 0;
#define NTP_RETRY_INTERVAL 30000  // retry NTP every 30s until synced

void setup() {
    // 1. Serial
    Serial.begin(115200);
    delay(500);
    Serial.println();
    Serial.println(F("=== BK7231T Power Strip ==="));

    // 2. LED
    led.begin();
    led.setMode(LedController::SLOW_BLINK);

    // 3. Relays (all off)
    relays.begin();

    // 4. Shared factory reset helper
    auto doFactoryReset = [&]() {
        Serial.println(F("*** FACTORY RESET ***"));
        wifi.clearCredentials();
        relays.clearConfig();
        resetCounter.clear();
        Serial.println(F("Factory reset complete — rebooting..."));
        delay(500);
        ESP.restart();
    };

    // 5. Power-cycle reset counter — rapid reboots trigger factory reset
    if (resetCounter.checkAndIncrement()) {
        doFactoryReset();
    }

    // 6. Button — check for factory-reset hold at boot
    bool factoryReset = button.checkBootFactoryReset();
    if (factoryReset) {
        doFactoryReset();
    }

    // 7. WiFi
    wifi.begin(factoryReset);

    // 8. Scheduler (time not synced yet — won't fire events)
    scheduler.begin();
    scheduler.setTimeSynced(false);
    scheduler.setCallback([](uint8_t relayIdx, bool turnOn) {
        relays.setRelay(relayIdx, turnOn);
        relays.flushState();
        Serial.printf("Sched: Switch %d -> %s\n", relayIdx + 1, turnOn ? "ON" : "OFF");
    });

    // 9. Web portal
    portal = new WebPortal(relays, wifi, scheduler);
    portal->begin();

    // 10. Runtime button init (after boot-check)
    button.begin();

    // 11. NTP time sync — start only if STA is actually connected
    if (wifi.isStaConnected()) {
        ntp.request();
        lastNtpRetry = millis();
    }

    // 12. Track boot time to auto-clear reset counter after 5s uptime
    static unsigned long bootTime = millis();

    // 13. Done — LED starts blinking (not connected)
    led.setMode(LedController::SLOW_BLINK);
    Serial.print(F("IP: "));
    Serial.println(wifi.getIp());
    Serial.println(F("Ready."));

    // Mark bootTime after all init
    bootTime = millis();

    // 14. If counter is active, schedule its clear
    // (handled in loop() to avoid blocking)
}

// Track last relay state for flush
static bool prevRelayState[NUM_RELAYS] = {false, false, false, false};

// Reset counter auto-clear timer
static unsigned long resetCounterBootTime = 0;
static bool resetCounterClearPending = false;

void loop() {
    // Button — short press turns all relays off
    if (button.poll() == BUTTON_SHORT_PRESS && wifi.isStaConnected()) {
        Serial.println(F("Button: Short press — turning all off"));
        relays.setAll(false);
        relays.flushState();
    }

    // Auto-clear reset counter after 5s of uptime (no rapid power cycles)
    if (!resetCounterClearPending) {
        resetCounterBootTime = millis();
        resetCounterClearPending = true;
    }
    if (resetCounterClearPending && millis() - resetCounterBootTime >= ResetCounter::RESET_CLEAR_MS) {
        resetCounter.clear();
        resetCounterClearPending = false;
    }

    // Web server
    if (portal) {
        portal->handleClient();
    }

    // WiFi periodic STA retry (AP+STA concurrent mode)
    wifi.tick();

    // NTP time sync
    ntp.tick();

    // If NTP just synced, update scheduler + apply power-on + stop AP
    if (ntp.isSynced() && !scheduler.isTimeSynced()) {
        scheduler.setTimeSynced(true);
        Serial.println(F("Sched: Time synced — schedules activated"));
        relays.applyPowerOnBehavior();
        // STA connected + time synced — no longer need AP
        wifi.stopAp();

        // Register this device's IP with Cloudflare Worker
        cfReg.registerDevice();
    }

    // Retry NTP if not synced — every 30 seconds
    if (wifi.isStaConnected() && !ntp.isSynced() && millis() - lastNtpRetry > NTP_RETRY_INTERVAL) {
        Serial.println(F("NTP: Retrying sync..."));
        ntp.request();
        lastNtpRetry = millis();
    }

    // If time is synced, compute local time and tick scheduler
    if (scheduler.isTimeSynced()) {
        uint8_t hour, minute, weekday;
        ntp.getLocalTimeComponents(hour, minute, weekday);
        scheduler.tick(hour, minute, weekday);
    }

    // Save state when relay changes (from web API)
    for (uint8_t i = 0; i < NUM_RELAYS; i++) {
        if (relays.getRelay(i) != prevRelayState[i]) {
            prevRelayState[i] = relays.getRelay(i);
            relays.flushState();
        }
    }

    // Cloudflare registration retry tick
    cfReg.tick();

    // LED status: Blink=no STA, Off=STA+allOff, On=STA+anyOn
    if (!wifi.isStaConnected()) {
        led.setMode(LedController::SLOW_BLINK);
    } else {
        if (relays.anyOn()) {
            led.setMode(LedController::ON);
        } else {
            led.setMode(LedController::OFF);
        }
    }

    // LED status blink
    led.tick();
}
