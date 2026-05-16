#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include <Arduino.h>
#include <WebServer.h>
#include <WiFiUdp.h>
#include <mDNS.h>

class RelayController;  // forward decl
class WifiManager;

class WebPortal {
public:
    WebPortal(RelayController& relays, WifiManager& wifi);

    void begin();
    void handleClient();

private:
    WebServer _server;
    RelayController& _relays;
    WifiManager& _wifi;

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
    void handleOtaUpload();
    void handleOtaUploadFile();
    void handleNotFound();
};

#endif // WEB_PORTAL_H
