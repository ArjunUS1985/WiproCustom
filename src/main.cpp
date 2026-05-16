#include <Arduino.h>

#include "pins.h"
#include "relays.h"
#include "led.h"
#include "button.h"
#include "wifi_setup.h"
#include "web_portal.h"
#include "scheduler.h"

// --- Global instances ---
RelayController relays;
LedController   led;
ButtonHandler   button;
WifiManager     wifi;
Scheduler       scheduler;
WebPortal*      portal = nullptr;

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

    // 6. Scheduler
    scheduler.begin();
    scheduler.setCallback([](uint8_t relayIdx, bool turnOn) {
        relays.setRelay(relayIdx, turnOn);
        Serial.printf("Sched: Switch %d -> %s\n", relayIdx + 1, turnOn ? "ON" : "OFF");
    });

    // 7. Web portal
    portal = new WebPortal(relays, wifi, scheduler);
    portal->begin();

    // 8. Runtime button init (after boot-check)
    button.begin();

    // 9. Done
    led.setMode(wifi.isApMode() ? LedController::SLOW_BLINK : LedController::OFF);
    Serial.print(F("IP: "));
    Serial.println(wifi.getIp());
    Serial.println(F("Ready."));
}

void loop() {
    unsigned long now = millis();

    // Button — runtime toggle
    if (button.poll()) {
        relays.toggleAll();
    }

    // Web server
    if (portal) {
        portal->handleClient();
    }

    // Scheduler
    scheduler.tick(now);

    // LED status blink
    led.tick();
}
