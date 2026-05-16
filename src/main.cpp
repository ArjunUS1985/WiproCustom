#include <Arduino.h>

#include "pins.h"
#include "relays.h"
#include "led.h"
#include "button.h"
#include "wifi_setup.h"
#include "web_portal.h"

// --- Global instances ---
RelayController relays;
LedController   led;
ButtonHandler   button;
WifiManager     wifi;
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

    // 4. Relays (all off)
    relays.begin();

    // 5. Button — check for AP-reset hold at boot
    bool apReset = button.checkBootApReset();
    if (apReset) {
        Serial.println(F("Button held 5s at boot — clearing WiFi config & entering AP mode"));
        wifi.clearCredentials();
        // Will reboot after AP config, or just enter AP mode now
    }

    // 6. WiFi
    wifi.begin(apReset);

    // 7. Web portal
    portal = new WebPortal(relays, wifi);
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
    // Button — runtime toggle
    if (button.poll()) {
        relays.toggleAll();
    }

    // Web server
    if (portal) {
        portal->handleClient();
    }

    // LED status blink
    led.tick();
}
