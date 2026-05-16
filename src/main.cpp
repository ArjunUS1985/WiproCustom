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

// --- Global instances ---
RelayController relays;
LedController   led;
ButtonHandler   button;
WifiManager     wifi;
Scheduler       scheduler;
NtpClient       ntp;
WebPortal*      portal = nullptr;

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

    // 4. Button — check for AP-reset hold at boot
    bool apReset = button.checkBootApReset();
    if (apReset) {
        Serial.println(F("Button held 5s at boot — clearing WiFi config & entering AP mode"));
        wifi.clearCredentials();
    }

    // 5. WiFi
    wifi.begin(apReset);

    // 6. Scheduler (time not synced yet — won't fire events)
    scheduler.begin();
    scheduler.setTimeSynced(false);
    scheduler.setCallback([](uint8_t relayIdx, bool turnOn) {
        relays.setRelay(relayIdx, turnOn);
        relays.flushState();
        Serial.printf("Sched: Switch %d -> %s\n", relayIdx + 1, turnOn ? "ON" : "OFF");
    });

    // 7. Web portal
    portal = new WebPortal(relays, wifi, scheduler);
    portal->begin();

    // 8. Runtime button init (after boot-check)
    button.begin();

    // 9. NTP time sync — start if connected to STA
    if (!wifi.isApMode()) {
        ntp.request();
        lastNtpRetry = millis();
    }

    // 10. Done — LED starts blinking (not connected)
    led.setMode(LedController::SLOW_BLINK);
    Serial.print(F("IP: "));
    Serial.println(wifi.getIp());
    Serial.println(F("Ready."));
}

// Track last relay state for flush
static bool prevRelayState[NUM_RELAYS] = {false, false, false, false};

void loop() {
    // Button — long press (5s) reboots device
    if (button.poll() == BUTTON_LONG_HOLD) {
        Serial.println(F("Button: Long hold — rebooting..."));
        ESP.restart();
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
