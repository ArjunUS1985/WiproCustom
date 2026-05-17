#include "web_portal.h"
#include "relays.h"
#include "wifi_setup.h"
#include "scheduler.h"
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
<title>Smart Strip</title>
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
.relay-left{display:flex;align-items:center;gap:8px;flex:1;min-width:0}
.switch-name{font-size:1rem;font-weight:500;cursor:text;padding:2px 6px;border-radius:4px;border:1px solid transparent;min-width:60px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.switch-name:hover{border-color:#0f3460;background:rgba(255,255,255,.05)}
.switch-name.editing{border-color:#e94560;background:#1a1a2e;outline:0}
.relay-controls{display:flex;align-items:center;gap:10px}
.btn-sched{background:0;border:1px solid #0f3460;color:#aaa;padding:4px 10px;border-radius:6px;cursor:pointer;font-size:.8rem;white-space:nowrap}
.btn-sched:hover{border-color:#e94560;color:#e94560}
.btn-sched.active{border-color:#e94560;color:#e94560;background:rgba(233,69,96,.1)}
.btn-gear{background:0;border:none;color:#666;cursor:pointer;font-size:1rem;padding:2px 4px;transition:color .2s}
.btn-gear:hover{color:#e94560}
.toggle{position:relative;width:64px;height:32px;cursor:pointer;flex-shrink:0}
.toggle input{display:none}
.slider{position:absolute;inset:0;background:#555;border-radius:32px;transition:.3s;box-shadow:inset 0 2px 4px rgba(0,0,0,.3)}
.slider::before{content:'OFF';position:absolute;width:28px;height:28px;left:2px;top:2px;background:#fff;border-radius:50%;transition:.3s;display:flex;align-items:center;justify-content:center;font-size:.5rem;font-weight:700;color:#555;line-height:1}
.toggle input:checked+.slider{background:#27ae60}
.toggle input:checked+.slider::before{content:'ON';transform:translateX(32px);color:#27ae60}
.toggle.loading .slider::after{content:'';position:absolute;width:20px;height:20px;left:22px;top:6px;border:2px solid #555;border-top-color:#e94560;border-radius:50%;animation:spin .6s linear infinite;pointer-events:none;z-index:2}
.toggle.loading input:checked+.slider::after{left:38px}
@keyframes spin{to{transform:rotate(360deg)}}
.relay-actions{display:flex;gap:12px;margin-top:14px}
.btn{flex:1;padding:10px;border:none;border-radius:8px;font-size:.9rem;font-weight:600;cursor:pointer;transition:opacity .2s}
.btn:hover{opacity:.85}
.btn-primary{background:#e94560;color:#fff}
.btn-secondary{background:#0f3460;color:#eee}
.btn-danger{background:#c0392b;color:#fff}
.btn-warning{background:#e67e22;color:#fff}
.card-header{display:flex;align-items:center;justify-content:space-between;cursor:pointer;user-select:none}
.card-header h2{margin-bottom:0}
.collapse-icon{font-size:1.2rem;transition:transform .3s;color:#888}
.collapse-icon.open{transform:rotate(180deg)}
.card-body{overflow:hidden;max-height:600px;transition:max-height .35s ease,opacity .3s ease;opacity:1}
.card-body.collapsed{max-height:0;opacity:0;padding-top:0;padding-bottom:0;margin-top:0;margin-bottom:0}
.card-body.collapsed>*{display:none}
.form-group{margin-bottom:12px}
.form-group label{display:block;font-size:.85rem;margin-bottom:4px;color:#aaa}
.form-group input,.form-group select{width:100%;padding:10px;border:1px solid #0f3460;border-radius:8px;background:#1a1a2e;color:#eee;font-size:.9rem}
.form-group select{margin-bottom:8px}
#btnScan{margin-bottom:8px}
.schedule-section h3{font-size:1rem;color:#e94560;margin-bottom:10px}
.schedule-list{margin-bottom:12px}
.schedule-item{display:flex;align-items:center;justify-content:space-between;padding:8px 10px;background:#1a1a2e;border-radius:8px;margin-bottom:6px;font-size:.85rem;gap:8px}
.schedule-item .sched-action{font-weight:700;padding:2px 8px;border-radius:4px;font-size:.75rem}
.sched-action.on{background:rgba(39,174,96,.2);color:#27ae60}
.sched-action.off{background:rgba(192,57,43,.2);color:#e74c3c}
.schedule-item .sched-time{font-weight:600;color:#eee;font-size:.9rem}
.schedule-item .sched-days{color:#888;font-size:.75rem;flex:1}
.schedule-item .sched-del{background:0;border:none;color:#c0392b;cursor:pointer;font-size:1.1rem;padding:2px 6px;border-radius:4px}
.schedule-item .sched-del:hover{background:rgba(192,57,43,.2)}
.schedule-item.disabled{opacity:.5}
.schedule-form{background:#1a1a2e;border-radius:8px;padding:12px}
.schedule-form .form-row{display:flex;gap:8px;margin-bottom:10px;align-items:center;flex-wrap:wrap}
.schedule-form .form-row label{display:block;font-size:.75rem;color:#aaa;margin-bottom:2px}
.schedule-form select,.schedule-form input[type=time]{padding:8px;border:1px solid #0f3460;border-radius:6px;background:#16213e;color:#eee;font-size:.85rem}
.schedule-form .day-grid{display:flex;gap:4px;flex-wrap:wrap}
.schedule-form .day-btn{width:36px;height:36px;border-radius:50%;border:1px solid #0f3460;background:transparent;color:#888;font-size:.75rem;font-weight:600;cursor:pointer;transition:all .2s}
.schedule-form .day-btn.active{background:#e94560;border-color:#e94560;color:#fff}
.schedule-form .form-actions{display:flex;gap:8px;margin-top:10px}
.schedule-form .form-actions .btn{flex:1;padding:8px;font-size:.85rem}
.sched-empty{color:#666;font-size:.85rem;text-align:center;padding:16px;font-style:italic}
.sched-error{color:#e74c3c;font-size:.8rem;margin-top:6px;display:none}
.sched-error.show{display:block}
.section-divider{border:none;border-top:1px solid #0f3460;margin:12px 0}
.modal-overlay{position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,.6);display:flex;align-items:center;justify-content:center;z-index:100}
.modal-box{background:#16213e;border-radius:12px;padding:24px;max-width:340px;width:90%}
.modal-box h3{color:#e94560;margin-bottom:16px;font-size:1.1rem}
.poweron-option{display:flex;align-items:center;gap:10px;padding:10px 12px;margin-bottom:6px;border-radius:8px;cursor:pointer;border:1px solid #0f3460;transition:all .2s}
.poweron-option:hover{border-color:#e94560;background:rgba(233,69,96,.08)}
.poweron-option.selected{border-color:#e94560;background:rgba(233,69,96,.15)}
.poweron-option input[type=radio]{accent-color:#e94560}
.poweron-option label{flex:1;cursor:pointer;font-size:.9rem}
.poweron-desc{display:block;font-size:.75rem;color:#888;margin-top:2px}
.modal-close{width:100%;margin-top:12px}
.ota input[type=file]{display:block;margin-bottom:10px;color:#eee}
#btnOta{width:100%;margin-bottom:10px}
.progress-bar{width:100%;height:8px;background:#0f3460;border-radius:4px;overflow:hidden;margin-bottom:8px;display:none}
.progress-bar.active{display:block}
.progress-bar #otaBar{width:0%;height:100%;background:#e94560;transition:width .3s}
#otaStatus{font-size:.85rem;color:#aaa;text-align:center}
footer{text-align:center;font-size:.75rem;color:#555;margin-top:20px}
.nav-link{color:#e94560;text-decoration:none;font-size:.9rem;font-weight:600;transition:opacity .2s}
.nav-link:hover{opacity:.8;text-decoration:underline}
.badge-btn,.badge-link{background:#16213e;color:#aaa;padding:4px 10px;border-radius:12px;font-size:.8rem;cursor:pointer;border:none;text-decoration:none;transition:all .2s;line-height:1.4}
.badge-btn:hover,.badge-link:hover{color:#e94560;background:rgba(233,69,96,.1)}
</style>
</head>
<body>
<div class=container>
<header><h1>⚡ Smart Strip</h1><div class=status-bar><span id=wifiStatus class=badge>Connecting...</span><span id=ipAddress class=badge>--</span><button id=btnRefresh class=badge-btn title="Refresh">🔄</button><a href=/settings class=badge-link>⚙</a></div></header>
<section class=relays><h2>Switches</h2><div id=relayList></div><div class=relay-actions><button id=btnAllOn class="btn btn-primary">All On</button><button id=btnAllOff class="btn btn-danger">All Off</button></div></section>
<footer><p style=text-align:center;margin-bottom:8px><a href=/settings class=nav-link>⚙ Settings</a></p><p><span id=localTime>--:--</span> &mdash; Smart Strip</p><p style=font-size:.7rem;color:#555;margin-top:4px>Developed by Arjun Bhattacharjee</p></footer>
</div>
<script src=/script.js></script>
</body>
</html>
)=====";

// ================================================================
// Settings page — separate from the main switch-control page
// ================================================================

static const char SETTINGS_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>Settings — Smart Strip</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;background:#1a1a2e;color:#eee;min-height:100vh;display:flex;justify-content:center;padding:20px}
.container{max-width:520px;width:100%}
header{text-align:center;margin-bottom:24px}
header h1{font-size:1.8rem;color:#e94560}
.status-bar{display:flex;justify-content:center;gap:12px;margin-top:8px;align-items:center}
.badge{background:#16213e;padding:4px 12px;border-radius:12px;font-size:.8rem;color:#aaa}
section{background:#16213e;border-radius:12px;padding:20px;margin-bottom:16px}
section h2{font-size:1.1rem;margin-bottom:14px;color:#e94560}
.btn{flex:1;padding:10px;border:none;border-radius:8px;font-size:.9rem;font-weight:600;cursor:pointer;transition:opacity .2s}
.btn:hover{opacity:.85}
.btn-primary{background:#e94560;color:#fff}
.btn-secondary{background:#0f3460;color:#eee}
.btn-danger{background:#c0392b;color:#fff}
.btn-warning{background:#e67e22;color:#fff}
.relay-actions{display:flex;gap:12px;margin-top:14px}
.card-header{display:flex;align-items:center;justify-content:space-between;cursor:pointer;user-select:none}
.card-header h2{margin-bottom:0}
.collapse-icon{font-size:1.2rem;transition:transform .3s;color:#888}
.collapse-icon.open{transform:rotate(180deg)}
.card-body{overflow:hidden;max-height:600px;transition:max-height .35s ease,opacity .3s ease;opacity:1}
.card-body.collapsed{max-height:0;opacity:0;padding-top:0;padding-bottom:0;margin-top:0;margin-bottom:0}
.card-body.collapsed>*{display:none}
.form-group{margin-bottom:12px}
.form-group label{display:block;font-size:.85rem;margin-bottom:4px;color:#aaa}
.form-group input,.form-group select{width:100%;padding:10px;border:1px solid #0f3460;border-radius:8px;background:#1a1a2e;color:#eee;font-size:.9rem}
.form-group select{margin-bottom:8px}
#btnScan{margin-bottom:8px}
.schedule-section h3{font-size:1rem;color:#e94560;margin-bottom:10px}
.schedule-list{margin-bottom:12px}
.schedule-item{display:flex;align-items:center;justify-content:space-between;padding:8px 10px;background:#1a1a2e;border-radius:8px;margin-bottom:6px;font-size:.85rem;gap:8px}
.schedule-item .sched-action{font-weight:700;padding:2px 8px;border-radius:4px;font-size:.75rem}
.sched-action.on{background:rgba(39,174,96,.2);color:#27ae60}
.sched-action.off{background:rgba(192,57,43,.2);color:#e74c3c}
.schedule-item .sched-time{font-weight:600;color:#eee;font-size:.9rem}
.schedule-item .sched-days{color:#888;font-size:.75rem;flex:1}
.schedule-item .sched-del{background:0;border:none;color:#c0392b;cursor:pointer;font-size:1.1rem;padding:2px 6px;border-radius:4px}
.schedule-item .sched-del:hover{background:rgba(192,57,43,.2)}
.schedule-item.disabled{opacity:.5}
.schedule-form{background:#1a1a2e;border-radius:8px;padding:12px}
.schedule-form .form-row{display:flex;gap:8px;margin-bottom:10px;align-items:center;flex-wrap:wrap}
.schedule-form .form-row label{display:block;font-size:.75rem;color:#aaa;margin-bottom:2px}
.schedule-form select,.schedule-form input[type=time]{padding:8px;border:1px solid #0f3460;border-radius:6px;background:#16213e;color:#eee;font-size:.85rem}
.schedule-form .day-grid{display:flex;gap:4px;flex-wrap:wrap}
.schedule-form .day-btn{width:36px;height:36px;border-radius:50%;border:1px solid #0f3460;background:transparent;color:#888;font-size:.75rem;font-weight:600;cursor:pointer;transition:all .2s}
.schedule-form .day-btn.active{background:#e94560;border-color:#e94560;color:#fff}
.schedule-form .form-actions{display:flex;gap:8px;margin-top:10px}
.schedule-form .form-actions .btn{flex:1;padding:8px;font-size:.85rem}
.sched-empty{color:#666;font-size:.85rem;text-align:center;padding:16px;font-style:italic}
.sched-error{color:#e74c3c;font-size:.8rem;margin-top:6px;display:none}
.sched-error.show{display:block}
.section-divider{border:none;border-top:1px solid #0f3460;margin:12px 0}
.modal-overlay{position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,.6);display:flex;align-items:center;justify-content:center;z-index:100}
.modal-box{background:#16213e;border-radius:12px;padding:24px;max-width:340px;width:90%}
.modal-box h3{color:#e94560;margin-bottom:16px;font-size:1.1rem}
.poweron-option{display:flex;align-items:center;gap:10px;padding:10px 12px;margin-bottom:6px;border-radius:8px;cursor:pointer;border:1px solid #0f3460;transition:all .2s}
.poweron-option:hover{border-color:#e94560;background:rgba(233,69,96,.08)}
.poweron-option.selected{border-color:#e94560;background:rgba(233,69,96,.15)}
.poweron-option input[type=radio]{accent-color:#e94560}
.poweron-option label{flex:1;cursor:pointer;font-size:.9rem}
.poweron-desc{display:block;font-size:.75rem;color:#888;margin-top:2px}
.modal-close{width:100%;margin-top:12px}
.ota input[type=file]{display:block;margin-bottom:10px;color:#eee}
#btnOta{width:100%;margin-bottom:10px}
.progress-bar{width:100%;height:8px;background:#0f3460;border-radius:4px;overflow:hidden;margin-bottom:8px;display:none}
.progress-bar.active{display:block}
.progress-bar #otaBar{width:0%;height:100%;background:#e94560;transition:width .3s}
#otaStatus{font-size:.85rem;color:#aaa;text-align:center}
footer{text-align:center;font-size:.75rem;color:#555;margin-top:20px}
.nav-link{color:#e94560;text-decoration:none;font-size:.9rem;font-weight:600;transition:opacity .2s}
.nav-link:hover{opacity:.8;text-decoration:underline}
</style>
</head>
<body>
<div class=container>
<header><h1>⚙ Settings</h1><div class=status-bar><a href=/ class=nav-link>← Back to Switches</a></div></header>
<section id=scheduleSection class=schedule-section><div class=form-group><label for=schedSwitchSelect>Switch</label><select id=schedSwitchSelect><option value=0>Switch 1</option><option value=1>Switch 2</option><option value=2>Switch 3</option><option value=3>Switch 4</option></select><button id=btnOpenSched class="btn btn-secondary" style=margin-top:6px>Manage Schedule</button></div><h2>Schedule: <span id=schedSwitchName></span></h2><div id=scheduleList class=schedule-list></div><div class=schedule-form><div class=form-row><div><label>Action</label><select id=schedAction><option value=1>Turn ON</option><option value=0>Turn OFF</option></select></div><div><label>Time</label><input type=time id=schedTime value=08:00></div></div><div class=form-row><label>Days of Week</label><div class=day-grid id=schedDays><button class=day-btn data-day=1>Mo</button><button class=day-btn data-day=2>Tu</button><button class=day-btn data-day=3>We</button><button class=day-btn data-day=4>Th</button><button class=day-btn data-day=5>Fr</button><button class=day-btn data-day=6>Sa</button><button class=day-btn data-day=7>Su</button></div></div><p id=schedError class=sched-error></p><div class=form-actions><button id=btnSchedAdd class="btn btn-primary">Add Event</button><button id=btnSchedCancel class="btn btn-secondary">Cancel</button></div></div></section>
<section class=wifi-config><div class=card-header id=wifiCardHeader><h2>🌐 WiFi Configuration</h2><span class=collapse-icon id=wifiCollapseIcon>▼</span></div><div class="card-body collapsed" id=wifiCardBody><div class=form-group><label>Available Networks</label><button id=btnScan class="btn btn-secondary">Scan</button><select id=scanResults></select></div><div class=form-group><label for=wifiSsid>SSID</label><input type=text id=wifiSsid placeholder="Enter SSID"></div><div class=form-group><label for=wifiPass>Password</label><input type=password id=wifiPass placeholder="Enter password"></div><button id=btnSaveWifi class="btn btn-primary">Save & Reboot</button><button id=btnResetWifi class="btn btn-danger">Reset WiFi</button></div></section>
<section class=ota><h2>Firmware Update (OTA)</h2><p>Select a <code>.uf2</code> firmware file to upload.</p><input type=file id=otaFile accept=.uf2,.bin><button id=btnOta class="btn btn-warning">Upload Firmware</button><div id=otaProgress class=progress-bar><div id=otaBar></div></div><p id=otaStatus></p></section><section><div class=relay-actions><button id=btnRestart class="btn btn-secondary">🔄 Restart</button><button id=btnFactoryReset class="btn btn-danger">🗑 Factory Reset</button></div></section>
<div id=powerOnModal class=modal-overlay style=display:none><div class=modal-box><h3>⚙ <span id=powerOnTitle>Switch</span></h3><div id=powerOnOptions></div><button class="btn btn-secondary modal-close" id=btnPowerOnClose>Close</button></div></div>
<footer><p><a href=/ class=nav-link>← Back to Switches</a></p></footer>
</div>
<script src=/script.js></script>
<script src=/settings.js></script>
</body>
</html>
)=====";

// ================================================================
// JavaScript — served as external files so the browser caches them
// ================================================================

static const char SCRIPT_JS[] PROGMEM = R"=====(
const API='';let swNames=[];const loadingSw=new Set();
async function fetchStatus(){try{const r=await fetch(API+'/api/status');const d=await r.json();updSt(d)}catch(e){document.getElementById('wifiStatus').textContent='Offline'}}
function updSt(d){const w=document.getElementById('wifiStatus');if(d.wifi==='ap'){w.textContent='🔓 AP Mode';w.style.color='#e67e22'}else{w.textContent='📶 '+(d.ssid||'WiFi')+' ('+d.rssi+' dBm)';w.style.color='#2ecc71'}
document.getElementById('ipAddress').textContent=d.ip;if(d.local_time)document.getElementById('localTime').textContent=d.local_time;swNames=d.names||['Switch 1','Switch 2','Switch 3','Switch 4'];const list=document.getElementById('relayList');list.innerHTML='';d.relays.forEach((s,i)=>{const div=document.createElement('div');div.className='relay-item';div.innerHTML='<div class=relay-left><span class=switch-name data-idx="'+i+'">'+(swNames[i]||'Switch '+(i+1))+'</span></div><div class=relay-controls><label class=toggle'+(loadingSw.has(i)?' loading':'')+'><input type=checkbox'+(s?' checked':'')+' data-idx="'+i+'"><span class=slider></span></label></div>';list.appendChild(div);div.querySelector('input').addEventListener('change',function(){setRelay(i,this.checked?1:0)})
const ne=div.querySelector('.switch-name');ne.addEventListener('click',function(){const nn=prompt('Rename switch:',swNames[i]);if(nn&&nn.trim()&&nn.trim()!==swNames[i]){swNames[i]=nn.trim();ne.textContent=swNames[i];fetch(API+'/api/names',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({names:swNames})}).catch(e=>{})}})})}
async function setRelay(id,state){loadingSw.add(id);try{await fetch(API+'/api/relay',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id,state})});await fetchStatus()}catch(e){}loadingSw.delete(id);document.querySelectorAll('.toggle.loading').forEach(e=>e.classList.remove('loading'))}
async function setAll(state){const ids=[0,1,2,3];ids.forEach(i=>loadingSw.add(i));document.getElementById('btnAllOn').disabled=true;document.getElementById('btnAllOff').disabled=true;try{await fetch(API+'/api/all',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({state:state?1:0})});await fetchStatus()}catch(e){}loadingSw.clear();document.getElementById('btnAllOn').disabled=false;document.getElementById('btnAllOff').disabled=false;document.querySelectorAll('.toggle.loading').forEach(e=>e.classList.remove('loading'))}
document.addEventListener('DOMContentLoaded',function(){document.getElementById('btnAllOn').addEventListener('click',function(){setAll(true)})
document.getElementById('btnAllOff').addEventListener('click',function(){setAll(false)})
document.getElementById('btnRefresh').addEventListener('click',function(){fetchStatus()})
fetchStatus();setInterval(fetchStatus,5000)})
)=====";

static const char SETTINGS_JS[] PROGMEM = R"=====(
const API='';let editingSchedRelay=-1,selectedDays=0,powerOnVals=[0,0,0,0],poIdx=0;let switchNames=[];
const PO_LABELS=['Off','On','Last State'];const PO_DESC=['Always start turned off','Always start turned on','Restore state before power loss'];
async function fetchStatus(){try{const r=await fetch(API+'/api/status');return await r.json()}catch(e){return null}}
const dB=[0,1,2,4,8,16,32,64];const dN=['','Mon','Tue','Wed','Thu','Fri','Sat','Sun'];
function dayB(i){return dB[i]||0}
function d2s(m){if(m===0)return'Never';if(m===127)return'Every day';if(m===31)return'Weekdays';if(m===96)return'Weekends';const p=[];for(let d=1;d<=7;d++){if(m&dayB(d))p.push(dN[d].substring(0,2))}return p.join(', ')}
async function loadScheds(ri){try{const r=await fetch(API+'/api/schedules');const s=await r.json();renderScheds(ri,s)}catch(e){}}
function renderScheds(ri,all){const list=document.getElementById('scheduleList');const ev=all.filter(e=>e.relay===ri);if(!ev.length){list.innerHTML='<div class=sched-empty>No schedule events. Add one below.</div>';return}
list.innerHTML='';ev.sort((a,b)=>(a.hour*60+a.min)-(b.hour*60+b.min));ev.forEach(e=>{const d=document.createElement('div');d.className='schedule-item'+(e.enabled?'':' disabled');const ts=String(e.hour).padStart(2,'0')+':'+String(e.min).padStart(2,'0');d.innerHTML='<span class="sched-action '+(e.on?'on':'off')+'">'+(e.on?'ON':'OFF')+'</span><span class=sched-time>'+ts+'</span><span class=sched-days>'+d2s(e.days)+'</span><button class=sched-del data-id="'+e.id+'">✕</button>';list.appendChild(d);d.querySelector('.sched-del').addEventListener('click',function(){delSched(e.id,ri)})})}
async function delSched(id,ri){try{await fetch(API+'/api/schedule/del',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id})});loadScheds(ri)}catch(e){}}
function openSched(ri){editingSchedRelay=ri;selectedDays=0;document.getElementById('schedSwitchName').textContent=switchNames[ri]||('Switch '+(ri+1));document.getElementById('schedAction').value='1';document.getElementById('schedTime').value='08:00';document.getElementById('schedError').classList.remove('show');document.querySelectorAll('.day-btn').forEach(b=>b.classList.remove('active'));document.getElementById('scheduleSection').style.display='block';loadScheds(ri);document.getElementById('scheduleSection').scrollIntoView({behavior:'smooth'})}
async function addSched(){if(editingSchedRelay<0)return;const a=parseInt(document.getElementById('schedAction').value);const tv=document.getElementById('schedTime').value;const[hr,mn]=tv.split(':').map(Number);const el=document.getElementById('schedError');if(selectedDays===0){el.textContent='Select at least one day';el.classList.add('show');return}
try{const cr=await fetch(API+'/api/schedule/chk',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({relay:editingSchedRelay,hour:hr,min:mn})});const cd=await cr.json();if(cd.duplicate){el.textContent='Another event at same time for this switch';el.classList.add('show');return}}catch(e){}
el.classList.remove('show');try{await fetch(API+'/api/schedules',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({relay:editingSchedRelay,on:a===1,hour:hr,min:mn,days:selectedDays})});loadScheds(editingSchedRelay)}catch(e){el.textContent='Failed to add event';el.classList.add('show')}}
function closeSched(){editingSchedRelay=-1;document.getElementById('scheduleSection').style.display='block'}
let wifiCollapsed=true;function toggleWifi(){wifiCollapsed=!wifiCollapsed;const b=document.getElementById('wifiCardBody');const i=document.getElementById('wifiCollapseIcon');if(wifiCollapsed){b.classList.add('collapsed');i.classList.remove('open')}else{b.classList.remove('collapsed');i.classList.add('open')}}
async function scanWifi(){const sel=document.getElementById('scanResults');sel.innerHTML='<option>Scanning...</option>';try{const r=await fetch(API+'/api/wifi/scan');const n=await r.json();sel.innerHTML='';n.forEach(net=>{const o=document.createElement('option');o.value=net.ssid;o.textContent=net.ssid+' ('+net.rssi+' dBm)';sel.appendChild(o)});if(n.length===0)sel.innerHTML='<option>No networks found</option>'}catch(e){sel.innerHTML='<option>Scan failed</option>'}}
async function saveWifi(){const ssid=document.getElementById('wifiSsid').value.trim();const pass=document.getElementById('wifiPass').value.trim();if(!ssid)return alert('Enter an SSID');try{const r=await fetch(API+'/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid,pass})});const d=await r.json()}catch(e){alert('Failed to save WiFi')}}
async function resetWifi(){if(!confirm('Clear WiFi config & enter AP mode?'))return;try{const r=await fetch(API+'/api/reset',{method:'POST'});const d=await r.json()}catch(e){alert('Failed to reset WiFi')}}
let otaFile=null;document.addEventListener('DOMContentLoaded',function(){document.getElementById('otaFile').addEventListener('change',function(e){otaFile=e.target.files[0]})})
async function startOta(){if(!otaFile)return alert('Select a firmware file');const btn=document.getElementById('btnOta');const prog=document.getElementById('otaProgress');const bar=document.getElementById('otaBar');const st=document.getElementById('otaStatus');btn.disabled=true;prog.classList.add('active');bar.style.width='0%';st.textContent='Uploading...'
const fd=new FormData();fd.append('firmware',otaFile);const xhr=new XMLHttpRequest();xhr.open('POST',API+'/api/ota');xhr.upload.addEventListener('progress',function(e){if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);bar.style.width=p+'%';st.textContent='Uploading... '+p+'%'}})
xhr.addEventListener('load',function(){if(xhr.status===200){st.textContent='Update successful! Rebooting...';bar.style.width='100%'}else{st.textContent='Update failed';btn.disabled=false}})
xhr.addEventListener('error',function(){st.textContent='Upload error';btn.disabled=false});xhr.send(fd)}
function openPowerOn(i){fetchStatus().then(function(d){if(!d)return;switchNames=d.names||['Switch 1','Switch 2','Switch 3','Switch 4'];powerOnVals=d.powerOn||[0,0,0,0];poIdx=i;document.getElementById('powerOnTitle').textContent='Power On Behavior - '+(switchNames[i]||('Switch '+(i+1)));renderPo();document.getElementById('powerOnModal').style.display='flex'})}
function renderPo(){const sel=powerOnVals[poIdx]||0;const c=document.getElementById('powerOnOptions');c.innerHTML='';for(let v=0;v<3;v++){const r=document.createElement('div');r.className='poweron-option'+(v===sel?' selected':'');r.innerHTML='<input type=radio name=po value='+v+(v===sel?' checked':'')+' id=po'+v+'><label for=po'+v+'>'+PO_LABELS[v]+'<span class=poweron-desc>'+PO_DESC[v]+'</span></label>';c.appendChild(r);r.querySelector('input').addEventListener('change',function(){setPo(poIdx,v)})}}
async function setPo(idx,val){powerOnVals[idx]=val;try{await fetch(API+'/api/poweron',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(powerOnVals)});renderPo()}catch(e){}}
document.addEventListener('DOMContentLoaded',function(){document.getElementById('btnOpenSched').addEventListener('click',function(){const idx=parseInt(document.getElementById('schedSwitchSelect').value);openSched(idx)})
document.getElementById('btnSchedAdd').addEventListener('click',addSched)
document.getElementById('btnSchedCancel').addEventListener('click',closeSched)
document.querySelectorAll('.day-btn').forEach(function(b){b.addEventListener('click',function(){const d=parseInt(b.dataset.day);if(selectedDays&dayB(d)){selectedDays&=~dayB(d);b.classList.remove('active')}else{selectedDays|=dayB(d);b.classList.add('active')}})})
document.getElementById('btnScan').addEventListener('click',scanWifi)
document.getElementById('btnSaveWifi').addEventListener('click',saveWifi)
document.getElementById('btnResetWifi').addEventListener('click',resetWifi)
document.getElementById('wifiCardHeader').addEventListener('click',toggleWifi)
document.getElementById('btnOta').addEventListener('click',startOta)
document.getElementById('btnRestart').addEventListener('click',function(){if(confirm('Restart device?')){fetch(API+'/api/restart',{method:'POST'}).catch(function(){})}})
document.getElementById('btnFactoryReset').addEventListener('click',function(){if(confirm('FACTORY RESET — all settings, WiFi config, and switch names will be erased. Continue?')){fetch(API+'/api/factory_reset',{method:'POST'}).catch(function(){})}})
document.getElementById('scanResults').addEventListener('change',function(){document.getElementById('wifiSsid').value=this.value})
document.getElementById('btnPowerOnClose').addEventListener('click',function(){document.getElementById('powerOnModal').style.display='none'})
fetchStatus().then(function(d){if(d){switchNames=d.names||['Switch 1','Switch 2','Switch 3','Switch 4'];powerOnVals=d.powerOn||[0,0,0,0]}})})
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

WebPortal::WebPortal(RelayController& relays, WifiManager& wifi, Scheduler& scheduler)
    : _server(80), _relays(relays), _wifi(wifi), _scheduler(scheduler) {}

void WebPortal::begin() {
    // --- REST API routes ---
    _server.on("/api/status", HTTP_GET,  [this]() { handleStatus(); });
    _server.on("/api/relay",  HTTP_POST, [this]() { handleRelayControl(); });
    _server.on("/api/all",    HTTP_POST, [this]() { handleAllControl(); });
    _server.on("/api/wifi",   HTTP_POST, [this]() { handleWifiConfig(); });
    _server.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
    _server.on("/api/reset",  HTTP_POST, [this]() { handleReset(); });

    // --- Switch names ---
    _server.on("/api/names", HTTP_GET,  [this]() { handleGetNames(); });
    _server.on("/api/names", HTTP_POST, [this]() { handleSetNames(); });

    // --- Schedules ---
    _server.on("/api/schedules",    HTTP_GET,  [this]() { handleGetSchedules(); });
    _server.on("/api/schedules",    HTTP_POST, [this]() { handleAddSchedule(); });
    _server.on("/api/schedule/upd", HTTP_POST, [this]() { handleUpdateSchedule(); });
    _server.on("/api/schedule/del", HTTP_POST, [this]() { handleDeleteSchedule(); });
    _server.on("/api/schedule/chk", HTTP_POST, [this]() { handleCheckDuplicate(); });

    // --- Power-on behavior ---
    _server.on("/api/poweron", HTTP_GET,  [this]() { handleGetPowerOn(); });
    _server.on("/api/poweron", HTTP_POST, [this]() { handleSetPowerOn(); });

    // --- OTA ---
    _server.on("/api/ota", HTTP_POST,
        [this]() { handleOtaUpload(); },
        [this]() { handleOtaUploadFile(); }
    );

    // --- Factory reset ---
    _server.on("/api/factory_reset", HTTP_POST, [this]() { handleFactoryReset(); });

    // --- Restart ---
    _server.on("/api/restart", HTTP_POST, [this]() {
        _server.send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
        _server.enableDelay(false);
        delay(500);
        ESP.restart();
    });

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
    json += "\"names\":[";
    for (int i = 0; i < NUM_RELAYS; i++) {
        if (i > 0) json += ",";
        json += "\"" + String(_relays.getName(i)) + "\"";
    }
    json += "],";
    json += "\"powerOn\":[";
    for (int i = 0; i < NUM_RELAYS; i++) {
        if (i > 0) json += ",";
        json += String((int)_relays.getPowerOn(i));
    }
    json += "],";
    json += "\"wifi\":\"" + String(_wifi.isApMode() ? "ap" : "connected") + "\",";
    json += "\"ssid\":\"" + _wifi.getSsid() + "\",";
    json += "\"rssi\":" + String(_wifi.getRssi()) + ",";
    json += "\"ip\":\"" + _wifi.getIp() + "\",";
    json += "\"time_synced\":" + String(_scheduler.isTimeSynced() ? "true" : "false") + ",";
    // Format local time as HH:MM
    char timeBuf[6];
    snprintf(timeBuf, sizeof(timeBuf), "%02u:%02u",
             _scheduler.getLastHour(), _scheduler.getLastMinute());
    json += "\"local_time\":\"" + String(timeBuf) + "\"";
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

void WebPortal::handleFactoryReset() {
    Serial.println(F("Web: Factory reset requested"));
    _wifi.clearCredentials();
    _relays.clearConfig();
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
// Switch Names — get/set custom names
// ============================================================

void WebPortal::handleGetNames() {
    String json = "[";
    for (int i = 0; i < NUM_RELAYS; i++) {
        if (i > 0) json += ",";
        json += "\"" + String(_relays.getName(i)) + "\"";
    }
    json += "]";
    _server.send(200, "application/json", json);
}

void WebPortal::handleSetNames() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    // Expected: {"names":["Socket 1","Socket 2","Lamp","Fan"]}
    int arrStart = body.indexOf('[');
    int arrEnd   = body.indexOf(']');
    if (arrStart < 0 || arrEnd < 0) {
        _server.send(400, "application/json", "{\"error\":\"invalid array\"}");
        return;
    }

    String arr = body.substring(arrStart + 1, arrEnd);
    int idx = 0;
    int q1 = 0;
    while ((q1 = arr.indexOf('"', q1)) >= 0 && idx < NUM_RELAYS) {
        int q2 = arr.indexOf('"', q1 + 1);
        if (q2 < 0) break;
        String name = arr.substring(q1 + 1, q2);
        _relays.setName(idx, name);
        idx++;
        q1 = q2 + 1;
    }

    _server.send(200, "application/json", "{\"ok\":true}");
}

// ============================================================
// Schedule CRUD
// ============================================================

// Helper: build a JSON array of schedules
static String buildSchedulesJson(Scheduler& sched) {
    String json = "[";
    const ScheduleEvent* evts = sched.getEvents();
    int cnt = sched.getEventCount();
    for (int i = 0; i < cnt; i++) {
        if (i > 0) json += ",";
        json += "{";
        json += "\"id\":" + String(evts[i].id) + ",";
        json += "\"relay\":" + String(evts[i].relayIdx) + ",";
        json += "\"on\":" + String(evts[i].turnOn ? "true" : "false") + ",";
        json += "\"hour\":" + String(evts[i].hour) + ",";
        json += "\"min\":" + String(evts[i].minute) + ",";
        json += "\"days\":" + String(evts[i].days) + ",";
        json += "\"enabled\":" + String(evts[i].enabled ? "true" : "false");
        json += "}";
    }
    json += "]";
    return json;
}

void WebPortal::handleGetSchedules() {
    _server.send(200, "application/json", buildSchedulesJson(_scheduler));
}

void WebPortal::handleAddSchedule() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    int relay = -1, hour = -1, min = -1, days = -1;
    bool turnOn = true;

    // Parse relay
    int idx;
    if ((idx = body.indexOf("\"relay\"")) >= 0) {
        int colon = body.indexOf(':', idx + 7);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        relay = body.substring(colon + 1, end).toInt();
    }
    // Parse on
    if ((idx = body.indexOf("\"on\"")) >= 0) {
        int colon = body.indexOf(':', idx + 4);
        turnOn = body.substring(colon + 1).toInt() || body.indexOf("true", colon) >= 0;
    }
    // Parse hour
    if ((idx = body.indexOf("\"hour\"")) >= 0) {
        int colon = body.indexOf(':', idx + 6);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        hour = body.substring(colon + 1, end).toInt();
    }
    // Parse min
    if ((idx = body.indexOf("\"min\"")) >= 0) {
        int colon = body.indexOf(':', idx + 5);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        min = body.substring(colon + 1, end).toInt();
    }
    // Parse days
    if ((idx = body.indexOf("\"days\"")) >= 0) {
        int colon = body.indexOf(':', idx + 6);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        days = body.substring(colon + 1, end).toInt();
    }

    if (relay < 0 || relay >= NUM_RELAYS || hour < 0 || hour > 23 || min < 0 || min > 59 || days < 0) {
        _server.send(400, "application/json", "{\"error\":\"invalid params\"}");
        return;
    }

    if (_scheduler.hasDuplicate((uint8_t)relay, (uint8_t)hour, (uint8_t)min)) {
        _server.send(409, "application/json", "{\"error\":\"duplicate time\"}");
        return;
    }

    int id = _scheduler.addEvent((uint8_t)relay, turnOn, (uint8_t)hour, (uint8_t)min, (uint8_t)days);
    if (id < 0) {
        _server.send(500, "application/json", "{\"error\":\"add failed\"}");
        return;
    }

    _server.send(200, "application/json", "{\"ok\":true,\"id\":" + String(id) + "}");
}

void WebPortal::handleUpdateSchedule() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    int id = -1, relay = -1, hour = -1, min = -1, days = -1;
    bool turnOn = true, enabled = true;
    int idx;

    if ((idx = body.indexOf("\"id\"")) >= 0) {
        int colon = body.indexOf(':', idx + 4);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        id = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"relay\"")) >= 0) {
        int colon = body.indexOf(':', idx + 7);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        relay = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"on\"")) >= 0) {
        int colon = body.indexOf(':', idx + 4);
        turnOn = body.indexOf("true", colon) >= 0;
    }
    if ((idx = body.indexOf("\"hour\"")) >= 0) {
        int colon = body.indexOf(':', idx + 6);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        hour = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"min\"")) >= 0) {
        int colon = body.indexOf(':', idx + 5);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        min = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"days\"")) >= 0) {
        int colon = body.indexOf(':', idx + 6);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        days = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"enabled\"")) >= 0) {
        int colon = body.indexOf(':', idx + 9);
        enabled = body.indexOf("true", colon) >= 0;
    }

    if (id < 0) {
        _server.send(400, "application/json", "{\"error\":\"invalid id\"}");
        return;
    }

    _scheduler.updateEvent((uint8_t)id, (uint8_t)relay, turnOn, (uint8_t)hour, (uint8_t)min, (uint8_t)days, enabled);
    _server.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleDeleteSchedule() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    int id = -1;
    int idx = body.indexOf("\"id\"");
    if (idx >= 0) {
        int colon = body.indexOf(':', idx + 4);
        int end = body.indexOf('}', colon);
        id = body.substring(colon + 1, end).toInt();
    }

    if (id < 0) {
        _server.send(400, "application/json", "{\"error\":\"invalid id\"}");
        return;
    }

    _scheduler.removeEvent((uint8_t)id);
    _server.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleCheckDuplicate() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    int relay = -1, hour = -1, min = -1, excludeId = -1;
    int idx;

    if ((idx = body.indexOf("\"relay\"")) >= 0) {
        int colon = body.indexOf(':', idx + 7);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        relay = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"hour\"")) >= 0) {
        int colon = body.indexOf(':', idx + 6);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        hour = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"min\"")) >= 0) {
        int colon = body.indexOf(':', idx + 5);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        min = body.substring(colon + 1, end).toInt();
    }
    if ((idx = body.indexOf("\"exclude\"")) >= 0) {
        int colon = body.indexOf(':', idx + 9);
        int end = body.indexOf(',', colon);
        if (end < 0) end = body.indexOf('}', colon);
        excludeId = body.substring(colon + 1, end).toInt();
    }

    bool dup = _scheduler.hasDuplicate((uint8_t)relay, (uint8_t)hour, (uint8_t)min, (int8_t)excludeId);
    _server.send(200, "application/json", "{\"duplicate\":" + String(dup ? "true" : "false") + "}");
}

// ============================================================
// Power-on behavior — per-channel startup state
// ============================================================

void WebPortal::handleGetPowerOn() {
    String json = "[";
    for (int i = 0; i < NUM_RELAYS; i++) {
        if (i > 0) json += ",";
        json += String((int)_relays.getPowerOn(i));
    }
    json += "]";
    _server.send(200, "application/json", json);
}

void WebPortal::handleSetPowerOn() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing body\"}");
        return;
    }

    String body = _server.arg("plain");
    // Expected: [1,0,2,0] or {"0":1,"1":0,"2":2,"3":0}
    int arrStart = body.indexOf('[');
    if (arrStart >= 0) {
        int arrEnd = body.indexOf(']');
        if (arrEnd < 0) { _server.send(400, "application/json", "{\"error\":\"invalid\"}"); return; }
        String arr = body.substring(arrStart + 1, arrEnd);
        int idx = 0;
        int pos = 0;
        while (pos < (int)arr.length() && idx < NUM_RELAYS) {
            while (pos < (int)arr.length() && (arr[pos] == ' ' || arr[pos] == ',')) pos++;
            if (pos >= (int)arr.length()) break;
            int val = arr.substring(pos).toInt();
            _relays.setPowerOn((uint8_t)idx, (PowerOnBehavior)val);
            idx++;
            // Skip digits
            while (pos < (int)arr.length() && (arr[pos] >= '0' && arr[pos] <= '9')) pos++;
        }
        _server.send(200, "application/json", "{\"ok\":true}");
    } else {
        // Object format: {"0":1,"1":0,...}
        for (int i = 0; i < NUM_RELAYS; i++) {
            String key = "\"" + String(i) + "\"";
            int ki = body.indexOf(key);
            if (ki >= 0) {
                int colon = body.indexOf(':', ki + key.length());
                int end = body.indexOf(',', colon);
                if (end < 0) end = body.indexOf('}', colon);
                int val = body.substring(colon + 1, end).toInt();
                _relays.setPowerOn((uint8_t)i, (PowerOnBehavior)val);
            }
        }
        _server.send(200, "application/json", "{\"ok\":true}");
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

    // Serve script.js (PROGMEM, cached by browser)
    if (uri == "/script.js") {
        _server.sendHeader("Cache-Control", "public, max-age=86400");
        _server.send_P(200, "application/javascript", SCRIPT_JS);
        return;
    }

    // Serve settings.js (PROGMEM, cached by browser)
    if (uri == "/settings.js") {
        _server.sendHeader("Cache-Control", "public, max-age=86400");
        _server.send_P(200, "application/javascript", SETTINGS_JS);
        return;
    }

    // Serve style.css inline (embedded in the HTML already)
    if (uri == "/style.css") {
        _server.send_P(200, "text/css", PSTR("/* embedded in index.html */"));
        return;
    }

    // Settings page route
    if (uri == "/settings" || uri == "/settings.html") {
        _server.send_P(200, "text/html", SETTINGS_HTML);
        return;
    }

    // Everything else → main portal page (captive portal compatibility)
    // This ensures any captive portal detection URL (captive.apple.com,
    // connectivitycheck.gstatic.com, etc.) serves our portal page,
    // triggering the OS captive portal assistant.
    _server.send_P(200, "text/html", INDEX_HTML);
}
