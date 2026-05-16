#include "web_portal.h"
#include "relays.h"
#include "wifi_setup.h"
#include <Update.h>

// ================================================================
// Embedded web assets (PROGMEM) — served instead of filesystem
// ================================================================

static const char INDEX_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>Power Strip Control</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;background:#1a1a2e;color:#eee;min-height:100vh;display:flex;justify-content:center;padding:20px}
.container{max-width:520px;width:100%}
header{text-align:center;margin-bottom:24px}
header h1{font-size:1.8rem;color:#e94560}
.status-bar{display:flex;justify-content:center;gap:12px;margin-top:8px}
.badge{background:#16213e;padding:4px 12px;border-radius:12px;font-size:.8rem;color:#aaa}
section{background:#16213e;border-radius:12px;padding:20px;margin-bottom:16px}
section h2{font-size:1.1rem;margin-bottom:14px;color:#e94560}
.relay-item{display:flex;align-items:center;justify-content:space-between;padding:10px 0;border-bottom:1px solid #0f3460}
.relay-item:last-child{border-bottom:none}
.relay-label{font-size:1rem;font-weight:500}
.toggle{position:relative;width:48px;height:26px;cursor:pointer}
.toggle input{display:none}
.slider{position:absolute;inset:0;background:#444;border-radius:26px;transition:.3s}
.slider::before{content:'';position:absolute;width:20px;height:20px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.3s}
.toggle input:checked+.slider{background:#e94560}
.toggle input:checked+.slider::before{transform:translateX(22px)}
.relay-actions{display:flex;gap:12px;margin-top:14px}
.btn{flex:1;padding:10px;border:none;border-radius:8px;font-size:.9rem;font-weight:600;cursor:pointer;transition:opacity .2s}
.btn:hover{opacity:.85}
.btn-primary{background:#e94560;color:#fff}
.btn-secondary{background:#0f3460;color:#eee}
.btn-danger{background:#c0392b;color:#fff}
.btn-warning{background:#e67e22;color:#fff}
.form-group{margin-bottom:12px}
.form-group label{display:block;font-size:.85rem;margin-bottom:4px;color:#aaa}
.form-group input,.form-group select{width:100%;padding:10px;border:1px solid #0f3460;border-radius:8px;background:#1a1a2e;color:#eee;font-size:.9rem}
.form-group select{margin-bottom:8px}
#btnScan{margin-bottom:8px}
.ota input[type=file]{display:block;margin-bottom:10px;color:#eee}
#btnOta{width:100%;margin-bottom:10px}
.progress-bar{width:100%;height:8px;background:#0f3460;border-radius:4px;overflow:hidden;margin-bottom:8px;display:none}
.progress-bar.active{display:block}
.progress-bar #otaBar{width:0%;height:100%;background:#e94560;transition:width .3s}
#otaStatus{font-size:.85rem;color:#aaa;text-align:center}
footer{text-align:center;font-size:.75rem;color:#555;margin-top:20px}
</style>
</head>
<body>
<div class=container>
<header><h1>⚡ Power Strip</h1><div class=status-bar><span id=wifiStatus class=badge>Connecting...</span><span id=ipAddress class=badge>--</span></div></header>
<section class=relays><h2>Switches</h2><div id=relayList></div><div class=relay-actions><button id=btnAllOn class="btn btn-primary">All On</button><button id=btnAllOff class="btn btn-danger">All Off</button></div></section>
<section class=wifi-config><h2>WiFi Configuration</h2><div class=form-group><label>Available Networks</label><button id=btnScan class="btn btn-secondary">Scan</button><select id=scanResults></select></div><div class=form-group><label for=wifiSsid>SSID</label><input type=text id=wifiSsid placeholder="Enter SSID"></div><div class=form-group><label for=wifiPass>Password</label><input type=password id=wifiPass placeholder="Enter password"></div><button id=btnSaveWifi class="btn btn-primary">Save & Reboot</button><button id=btnResetWifi class="btn btn-danger">Reset WiFi</button></section>
<section class=ota><h2>Firmware Update (OTA)</h2><p>Select a <code>.uf2</code> firmware file to upload.</p><input type=file id=otaFile accept=.uf2,.bin><button id=btnOta class="btn btn-warning">Upload Firmware</button><div id=otaProgress class=progress-bar><div id=otaBar></div></div><p id=otaStatus></p></section>
<footer><p>BK7231T Power Strip &mdash; LibreTiny + PlatformIO</p></footer>
</div>
<script>
const API='';
async function fetchStatus(){try{const r=await fetch(API+'/api/status');const d=await r.json();updateStatus(d)}catch(e){document.getElementById('wifiStatus').textContent='Offline'}}
function updateStatus(d){const w=document.getElementById('wifiStatus');if(d.wifi==='ap'){w.textContent='🔓 AP Mode';w.style.color='#e67e22'}else{w.textContent='📶 Connected ('+d.rssi+' dBm)';w.style.color='#2ecc71'}
document.getElementById('ipAddress').textContent=d.ip;const list=document.getElementById('relayList');list.innerHTML='';const labels=['Switch 1','Switch 2','Switch 3','Switch 4'];d.relays.forEach((s,i)=>{const div=document.createElement('div');div.className='relay-item';div.innerHTML='<span class="relay-label">'+labels[i]+'</span><label class="toggle"><input type="checkbox"'+(s?' checked':'')+' data-idx="'+i+'"><span class="slider"></span></label>';list.appendChild(div);div.querySelector('input').addEventListener('change',function(){setRelay(i,this.checked?1:0)})})}
async function setRelay(id,state){await fetch(API+'/api/relay',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id,state})})}
async function setAll(state){await fetch(API+'/api/all',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({state:state?1:0})});fetchStatus()}
async function scanWifi(){const sel=document.getElementById('scanResults');sel.innerHTML='<option>Scanning...</option>';try{const r=await fetch(API+'/api/wifi/scan');const n=await r.json();sel.innerHTML='';n.forEach(net=>{const o=document.createElement('option');o.value=net.ssid;o.textContent=net.ssid+' ('+net.rssi+' dBm)';sel.appendChild(o)});if(n.length===0)sel.innerHTML='<option>No networks found</option>'}catch(e){sel.innerHTML='<option>Scan failed</option>'}}
async function saveWifi(){const ssid=document.getElementById('wifiSsid').value.trim();const pass=document.getElementById('wifiPass').value.trim();if(!ssid)return alert('Enter an SSID');try{const r=await fetch(API+'/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid,pass})});const d=await r.json();if(d.rebooting)document.getElementById('wifiStatus').textContent='Rebooting...'}catch(e){alert('Failed to save WiFi')}}
async function resetWifi(){if(!confirm('Clear WiFi config & enter AP mode?'))return;try{const r=await fetch(API+'/api/reset',{method:'POST'});const d=await r.json();if(d.rebooting)document.getElementById('wifiStatus').textContent='Rebooting...'}catch(e){alert('Failed to reset WiFi')}}
let otaFile=null;document.getElementById('otaFile').addEventListener('change',function(e){otaFile=e.target.files[0]})
async function startOta(){if(!otaFile)return alert('Select a firmware file');const btn=document.getElementById('btnOta');const prog=document.getElementById('otaProgress');const bar=document.getElementById('otaBar');const st=document.getElementById('otaStatus');btn.disabled=true;prog.classList.add('active');bar.style.width='0%';st.textContent='Uploading...'
const fd=new FormData();fd.append('firmware',otaFile);const xhr=new XMLHttpRequest();xhr.open('POST',API+'/api/ota');xhr.upload.addEventListener('progress',function(e){if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);bar.style.width=p+'%';st.textContent='Uploading... '+p+'%'}})
xhr.addEventListener('load',function(){if(xhr.status===200){st.textContent='Update successful! Rebooting...';bar.style.width='100%'}else{st.textContent='Update failed';btn.disabled=false}})
xhr.addEventListener('error',function(){st.textContent='Upload error';btn.disabled=false});xhr.send(fd)}
document.addEventListener('DOMContentLoaded',function(){document.getElementById('btnAllOn').addEventListener('click',function(){setAll(true)})
document.getElementById('btnAllOff').addEventListener('click',function(){setAll(false)})
document.getElementById('btnScan').addEventListener('click',scanWifi)
document.getElementById('btnSaveWifi').addEventListener('click',saveWifi)
document.getElementById('btnResetWifi').addEventListener('click',resetWifi)
document.getElementById('btnOta').addEventListener('click',startOta)
document.getElementById('scanResults').addEventListener('change',function(){document.getElementById('wifiSsid').value=this.value})
fetchStatus();setInterval(fetchStatus,2000)})
</script>
</body>
</html>
)=====";

// MIME types map
static const char* getMimeType(const String& path) {
    if (path.endsWith(".html")) return "text/html";
    if (path.endsWith(".css"))  return "text/css";
    if (path.endsWith(".js"))   return "application/javascript";
    if (path.endsWith(".json")) return "application/json";
    if (path.endsWith(".png"))  return "image/png";
    if (path.endsWith(".svg"))  return "image/svg+xml";
    if (path.endsWith(".ico"))  return "image/x-icon";
    return "text/plain";
}

WebPortal::WebPortal(RelayController& relays, WifiManager& wifi)
    : _server(80), _relays(relays), _wifi(wifi) {}

void WebPortal::begin() {
    // --- REST API routes ---
    _server.on("/api/status", HTTP_GET,  [this]() { handleStatus(); });
    _server.on("/api/relay",  HTTP_POST, [this]() { handleRelayControl(); });
    _server.on("/api/all",    HTTP_POST, [this]() { handleAllControl(); });
    _server.on("/api/wifi",   HTTP_POST, [this]() { handleWifiConfig(); });
    _server.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
    _server.on("/api/reset",  HTTP_POST, [this]() { handleReset(); });

    // --- OTA ---
    _server.on("/api/ota", HTTP_POST,
        [this]() { handleOtaUpload(); },
        [this]() { handleOtaUploadFile(); }
    );

    // --- Static files (catch-all) ---
    _server.onNotFound([this]() { handleNotFound(); });

    _server.begin();

    // Start captive portal DNS server on port 53
    _dnsUdp.begin(53);
    Serial.println(F("DNS server started on port 53"));

    // Start mDNS — accessible as "powerstrip.local"
    if (_mdns.begin("powerstrip")) {
        _mdns.addService("http", "tcp", 80);
        _mdns.addServiceTxt("http", "tcp", "board", "bk7231t");
        Serial.println(F("mDNS: http://powerstrip.local"));
    } else {
        Serial.println(F("mDNS: failed to start"));
    }
}

void WebPortal::handleClient() {
    _server.handleClient();
    _processDnsRequest();
}

// ============================================================
// REST API Handlers
// ============================================================

void WebPortal::handleStatus() {
    String json = "{";
    json += "\"relays\":[";
    for (int i = 0; i < NUM_RELAYS; i++) {
        if (i > 0) json += ",";
        json += _relays.getRelay(i) ? "1" : "0";
    }
    json += "],";
    json += "\"wifi\":\"" + String(_wifi.isApMode() ? "ap" : "connected") + "\",";
    json += "\"rssi\":" + String(_wifi.getRssi()) + ",";
    json += "\"ip\":\"" + _wifi.getIp() + "\"";
    json += "}";
    _server.send(200, "application/json", json);
}

void WebPortal::handleRelayControl() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    // Simple JSON parse (manual — no ArduinoJson dependency)
    String body = _server.arg("plain");
    int id = -1, state = -1;

    int idIdx = body.indexOf("\"id\"");
    if (idIdx >= 0) {
        int colon = body.indexOf(':', idIdx + 3);
        int comma = body.indexOf(',', colon);
        int end  = body.indexOf('}', colon);
        int stop = (comma > 0 && comma < end) ? comma : end;
        id = body.substring(colon + 1, stop).toInt();
    }

    int stateIdx = body.indexOf("\"state\"");
    if (stateIdx >= 0) {
        int colon = body.indexOf(':', stateIdx + 6);
        int comma = body.indexOf(',', colon);
        int end  = body.indexOf('}', colon);
        int stop = (comma > 0 && comma < end) ? comma : end;
        state = body.substring(colon + 1, stop).toInt();
    }

    if (id < 0 || id >= NUM_RELAYS || state < 0 || state > 1) {
        _server.send(400, "application/json", "{\"error\":\"invalid params\"}");
        return;
    }

    _relays.setRelay((uint8_t)id, state == 1);
    _server.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleAllControl() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    int state = -1;

    int stateIdx = body.indexOf("\"state\"");
    if (stateIdx >= 0) {
        int colon = body.indexOf(':', stateIdx + 6);
        int end  = body.indexOf('}', colon);
        state = body.substring(colon + 1, end).toInt();
    }

    if (state < 0 || state > 1) {
        _server.send(400, "application/json", "{\"error\":\"invalid state\"}");
        return;
    }

    _relays.setAll(state == 1);
    _server.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleWifiConfig() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    String ssid, pass;

    int ssidIdx = body.indexOf("\"ssid\"");
    if (ssidIdx >= 0) {
        int colon = body.indexOf(':', ssidIdx + 5);
        int q1 = body.indexOf('"', colon + 1);
        int q2 = body.indexOf('"', q1 + 1);
        if (q1 >= 0 && q2 > q1) ssid = body.substring(q1 + 1, q2);
    }

    int passIdx = body.indexOf("\"pass\"");
    if (passIdx >= 0) {
        int colon = body.indexOf(':', passIdx + 5);
        int q1 = body.indexOf('"', colon + 1);
        int q2 = body.indexOf('"', q1 + 1);
        if (q1 >= 0 && q2 > q1) pass = body.substring(q1 + 1, q2);
    }

    if (ssid.length() == 0) {
        _server.send(400, "application/json", "{\"error\":\"missing ssid\"}");
        return;
    }

    _wifi.saveCredentials(ssid, pass);
    _server.send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");

    // Allow response to be sent before reboot
    _server.enableDelay(false);
    delay(500);
    ESP.restart();
}

void WebPortal::handleWifiScan() {
    String json = _wifi.scanNetworks();
    _server.send(200, "application/json", json);
}

void WebPortal::handleReset() {
    _wifi.clearCredentials();
    _server.send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
    _server.enableDelay(false);
    delay(500);
    ESP.restart();
}

// ============================================================
// OTA — firmware upload via UF2 file
// ============================================================

void WebPortal::handleOtaUpload() {
    // This handler is called by WebServer after the upload is fully processed.
    // The upload handler (handleOtaUploadFile) already sent the response,
    // so we do nothing here to avoid double-sending.
}

void WebPortal::handleOtaUploadFile() {
    HTTPUpload& upload = _server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("\nOTA: Starting upload of '%s' (%u bytes)\n",
                      upload.filename.c_str(), upload.totalSize);

        // Use UPDATE_SIZE_UNKNOWN if size is 0 (multipart may not know size upfront)
        size_t size = (upload.totalSize > 0) ? upload.totalSize : UPDATE_SIZE_UNKNOWN;

        if (!Update.begin(size)) {
            Serial.print(F("OTA: Update.begin() FAILED — "));
            Update.printError(Serial);
        } else {
            Serial.println(F("OTA: Update.begin() OK"));
        }

    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.hasError()) return;

        size_t written = Update.write(upload.buf, upload.currentSize);
        if (written != upload.currentSize) {
            Serial.printf("OTA: Write error (wrote %u / %u)\n",
                          written, upload.currentSize);
            Update.printError(Serial);
        }

    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.hasError()) {
            Serial.print(F("OTA: Aborted due to prior error — "));
            Update.printError(Serial);
            _server.send(500, "application/json",
                         "{\"error\":\"update failed, check serial\"}");
            return;
        }

        if (Update.end(true)) {
            Serial.printf("OTA: SUCCESS — %u bytes received. Rebooting...\n",
                          upload.totalSize);
            _server.send(200, "application/json",
                         "{\"ok\":true,\"rebooting\":true}");
            _server.enableDelay(false);
            delay(300);
            Serial.println(F("OTA: ESP.restart()"));
            ESP.restart();
        } else {
            Serial.print(F("OTA: Update.end() FAILED — "));
            Update.printError(Serial);
            _server.send(500, "application/json",
                         "{\"error\":\"firmware activation failed\"}");
        }

    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Serial.println(F("OTA: Upload aborted by client"));
        Update.abort();
    }
}

// ============================================================
// Captive Portal DNS — resolves all domains to 192.168.4.1
// ============================================================

void WebPortal::_processDnsRequest() {
    if (!_dnsUdp.parsePacket()) return;

    int len = _dnsUdp.read(_dnsBuf, sizeof(_dnsBuf) - 1);
    if (len < 12) return;  // Packet too short

    // Check QR bit — skip if already a response
    if (_dnsBuf[2] & 0x80) return;

    // Build DNS response
    memset(_dnsReply, 0, sizeof(_dnsReply));

    // Transaction ID (bytes 0-1): copy from request
    _dnsReply[0] = _dnsBuf[0];
    _dnsReply[1] = _dnsBuf[1];

    // Flags: response + recursion desired + recursion available
    _dnsReply[2] = 0x81;
    _dnsReply[3] = 0x80;

    // Question count: copy from request
    _dnsReply[4] = _dnsBuf[4];
    _dnsReply[5] = _dnsBuf[5];

    // Answer count: 1
    _dnsReply[6] = 0x00;
    _dnsReply[7] = 0x01;

    // Copy the question section (after 12-byte header)
    int qLen = len - 12;
    if (qLen > 200) qLen = 200;
    memcpy(_dnsReply + 12, _dnsBuf + 12, qLen);

    // Append answer: pointer to name, type A, class IN, TTL, IP
    int pos = 12 + qLen;
    _dnsReply[pos++] = 0xC0;
    _dnsReply[pos++] = 0x0C;          // Name pointer
    _dnsReply[pos++] = 0x00;
    _dnsReply[pos++] = 0x01;          // Type A
    _dnsReply[pos++] = 0x00;
    _dnsReply[pos++] = 0x01;          // Class IN
    _dnsReply[pos++] = 0x00;
    _dnsReply[pos++] = 0x00;
    _dnsReply[pos++] = 0x3C;          // TTL = 60 seconds
    _dnsReply[pos++] = 0x00;
    _dnsReply[pos++] = 0x04;          // Data length = 4 bytes
    _dnsReply[pos++] = 192;           // IP: 192.168.4.1
    _dnsReply[pos++] = 168;
    _dnsReply[pos++] = 4;
    _dnsReply[pos++] = 1;

    _dnsUdp.beginPacket(_dnsUdp.remoteIP(), _dnsUdp.remotePort());
    _dnsUdp.write(_dnsReply, pos);
    _dnsUdp.endPacket();
}

// ============================================================
// Static file serving — embedded PROGMEM assets
// ============================================================

void WebPortal::handleNotFound() {
    String uri = _server.uri();

    // Serve style.css inline (embedded in the HTML already)
    if (uri == "/style.css") {
        _server.send_P(200, "text/css", PSTR("/* embedded in index.html */"));
        return;
    }

    // Serve script.js inline (embedded in the HTML already)
    if (uri == "/script.js") {
        _server.send_P(200, "application/javascript", PSTR("/* embedded in index.html */"));
        return;
    }

    // Everything else → portal page (captive portal compatibility)
    // This ensures any captive portal detection URL (captive.apple.com,
    // connectivitycheck.gstatic.com, etc.) serves our portal page,
    // triggering the OS captive portal assistant.
    _server.send_P(200, "text/html", INDEX_HTML);
}
