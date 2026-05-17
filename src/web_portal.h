#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include <Arduino.h>
#include <WebServer.h>
#include <WiFiUdp.h>
#include <mDNS.h>

class RelayController;  // forward decl
class WifiManager;
class Scheduler;        // forward decl

class WebPortal {
public:
    WebPortal(RelayController& relays, WifiManager& wifi, Scheduler& scheduler);

    void begin();
    void handleClient();

private:
    WebServer _server;
    RelayController& _relays;
    WifiManager& _wifi;
    Scheduler& _scheduler;

    // --- mDNS ---
    mDNS _mdns;

    // --- DNS captive portal ---
    WiFiUDP _dnsUdp;
    uint8_t _dnsBuf[256];
    uint8_t _dnsReply[256];
    void _processDnsRequest();

    // --- REST API handlers ---
    void handleStatus();
    void handleRelayControl();
    void handleAllControl();
    void handleWifiConfig();
    void handleWifiScan();
    void handleReset();
    void handleFactoryReset();
    void handleOtaUpload();
    void handleOtaUploadFile();
    void handleNotFound();

    // --- Switch names ---
    void handleGetNames();
    void handleSetNames();

    // --- Schedules ---
    void handleGetSchedules();
    void handleAddSchedule();
    void handleUpdateSchedule();
    void handleDeleteSchedule();
    void handleCheckDuplicate();

    // --- Power-on behavior ---
    void handleGetPowerOn();
    void handleSetPowerOn();
};

#endif // WEB_PORTAL_H
