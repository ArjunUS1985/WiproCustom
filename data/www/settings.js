/* ================================================================
   Power Strip Web Portal — Settings Page Script
   ================================================================ */

let editingSchedRelay = -1;
let selectedDays = 0;
let powerOnVals = [0, 0, 0, 0];
const PO_LABELS = ['Off', 'On', 'Last State'];
const PO_DESC = ['Always start turned off', 'Always start turned on', 'Restore state before power loss'];
let poIdx = 0;

// --- Schedule ---
async function loadSchedules(relayIdx) {
    try {
        const res = await fetch(`${API_BASE}/api/schedules`);
        const schedules = await res.json();
        renderSchedules(relayIdx, schedules);
    } catch (e) {
        console.error('Failed to load schedules');
    }
}

const DAY_NAMES = ['', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat', 'Sun'];
const DAY_BITS = [0, 1, 2, 4, 8, 16, 32, 64];

function dayBit(dayIdx) { return DAY_BITS[dayIdx] || 0; }

function daysToString(mask) {
    if (mask === 0) return 'Never';
    if (mask === 127) return 'Every day';
    if (mask === 31) return 'Weekdays';
    if (mask === 96) return 'Weekends';
    const parts = [];
    for (let d = 1; d <= 7; d++) {
        if (mask & dayBit(d)) parts.push(DAY_NAMES[d].substring(0, 2));
    }
    return parts.join(', ');
}

function renderSchedules(relayIdx, allSchedules) {
    const list = document.getElementById('scheduleList');
    const events = allSchedules.filter(s => s.relay === relayIdx);
    if (events.length === 0) {
        list.innerHTML = '<div class="sched-empty">No schedule events. Add one below.</div>';
        return;
    }

    list.innerHTML = '';
    events.sort((a, b) => (a.hour * 60 + a.min) - (b.hour * 60 + b.min));
    events.forEach(ev => {
        const div = document.createElement('div');
        div.className = 'schedule-item' + (ev.enabled ? '' : ' disabled');
        const timeStr = String(ev.hour).padStart(2, '0') + ':' + String(ev.min).padStart(2, '0');
        div.innerHTML = `
            <span class="sched-action ${ev.on ? 'on' : 'off'}">${ev.on ? 'ON' : 'OFF'}</span>
            <span class="sched-time">${timeStr}</span>
            <span class="sched-days">${daysToString(ev.days)}</span>
            <button class="sched-del" data-id="${ev.id}">✕</button>
        `;
        list.appendChild(div);
        div.querySelector('.sched-del').addEventListener('click', () => deleteSchedule(ev.id, relayIdx));
    });
}

async function deleteSchedule(id, relayIdx) {
    try {
        await fetch(`${API_BASE}/api/schedule/del`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ id })
        });
        loadSchedules(relayIdx);
    } catch (e) {
        console.error('Failed to delete schedule');
    }
}

function openSchedule(relayIdx) {
    // Fetch switch names from status first
    fetchStatus().then(() => {
        editingSchedRelay = relayIdx;
        selectedDays = 0;
        document.getElementById('schedSwitchName').textContent = switchNames[relayIdx] || ('Switch ' + (relayIdx + 1));
        document.getElementById('schedAction').value = '1';
        document.getElementById('schedTime').value = '08:00';
        document.getElementById('schedError').classList.remove('show');
        document.querySelectorAll('.day-btn').forEach(b => b.classList.remove('active'));
        document.getElementById('scheduleSection').style.display = 'block';
        loadSchedules(relayIdx);
        document.getElementById('scheduleSection').scrollIntoView({ behavior: 'smooth' });
    });
}

async function addSchedule() {
    if (editingSchedRelay < 0) return;

    const action = parseInt(document.getElementById('schedAction').value);
    const timeVal = document.getElementById('schedTime').value;
    const [hour, min] = timeVal.split(':').map(Number);
    const errorEl = document.getElementById('schedError');

    if (selectedDays === 0) {
        errorEl.textContent = 'Please select at least one day';
        errorEl.classList.add('show');
        return;
    }

    try {
        const chkRes = await fetch(`${API_BASE}/api/schedule/chk`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ relay: editingSchedRelay, hour, min })
        });
        const chkData = await chkRes.json();
        if (chkData.duplicate) {
            errorEl.textContent = 'Another event already exists at this time for this switch';
            errorEl.classList.add('show');
            return;
        }
    } catch (e) {}

    errorEl.classList.remove('show');

    try {
        await fetch(`${API_BASE}/api/schedules`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({
                relay: editingSchedRelay,
                on: action === 1,
                hour,
                min,
                days: selectedDays
            })
        });
        loadSchedules(editingSchedRelay);
    } catch (e) {
        errorEl.textContent = 'Failed to add schedule event';
        errorEl.classList.add('show');
    }
}

function closeSchedule() {
    editingSchedRelay = -1;
    document.getElementById('scheduleSection').style.display = 'block';
}

// --- WiFi Collapse ---
let wifiCollapsed = true;

function toggleWifiCollapse() {
    wifiCollapsed = !wifiCollapsed;
    const body = document.getElementById('wifiCardBody');
    const icon = document.getElementById('wifiCollapseIcon');
    if (wifiCollapsed) {
        body.classList.add('collapsed');
        icon.classList.remove('open');
    } else {
        body.classList.remove('collapsed');
        icon.classList.add('open');
    }
}

// --- WiFi scan ---
async function scanWifi() {
    const select = document.getElementById('scanResults');
    select.innerHTML = '<option>Scanning...</option>';
    try {
        const res = await fetch(`${API_BASE}/api/wifi/scan`);
        const networks = await res.json();
        select.innerHTML = '';
        networks.forEach(n => {
            const opt = document.createElement('option');
            opt.value = n.ssid;
            opt.textContent = `${n.ssid}  (${n.rssi} dBm)`;
            select.appendChild(opt);
        });
        if (networks.length === 0) {
            select.innerHTML = '<option>No networks found</option>';
        }
    } catch (e) {
        select.innerHTML = '<option>Scan failed</option>';
    }
}

async function saveWifi() {
    const ssid = document.getElementById('wifiSsid').value.trim();
    const pass = document.getElementById('wifiPass').value.trim();
    if (!ssid) return alert('Please enter an SSID');

    try {
        const res = await fetch(`${API_BASE}/api/wifi`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ ssid, pass })
        });
        const data = await res.json();
    } catch (e) {
        alert('Failed to save WiFi config');
    }
}

async function resetWifi() {
    if (!confirm('Clear WiFi config and enter AP mode?')) return;
    try {
        const res = await fetch(`${API_BASE}/api/reset`, { method: 'POST' });
        const data = await res.json();
    } catch (e) {
        alert('Failed to reset WiFi');
    }
}

// --- OTA ---
let otaFileData = null;

document.addEventListener('DOMContentLoaded', () => {
    document.getElementById('otaFile').addEventListener('change', function(e) {
        otaFileData = e.target.files[0];
    });
});

async function startOta() {
    if (!otaFileData) return alert('Please select a firmware file');

    const btn = document.getElementById('btnOta');
    const progress = document.getElementById('otaProgress');
    const bar = document.getElementById('otaBar');
    const status = document.getElementById('otaStatus');

    btn.disabled = true;
    progress.classList.remove('hidden');
    bar.style.width = '0%';
    status.textContent = 'Uploading...';

    const formData = new FormData();
    formData.append('firmware', otaFileData);

    try {
        const xhr = new XMLHttpRequest();
        xhr.open('POST', `${API_BASE}/api/ota`);

        xhr.upload.addEventListener('progress', (e) => {
            if (e.lengthComputable) {
                const pct = Math.round((e.loaded / e.total) * 100);
                bar.style.width = pct + '%';
                status.textContent = `Uploading... ${pct}%`;
            }
        });

        xhr.addEventListener('load', () => {
            if (xhr.status === 200) {
                status.textContent = 'Update successful! Rebooting...';
                bar.style.width = '100%';
            } else {
                status.textContent = 'Update failed (check console)';
                btn.disabled = false;
            }
        });

        xhr.addEventListener('error', () => {
            status.textContent = 'Upload error';
            btn.disabled = false;
        });

        xhr.send(formData);
    } catch (e) {
        status.textContent = 'Error: ' + e.message;
        btn.disabled = false;
    }
}

// --- Power-on settings ---
function openPowerOn(i) {
    // Fetch latest powerOn values and names
    fetchStatus().then(() => {
        poIdx = i;
        document.getElementById('powerOnTitle').textContent = 'Power On Behavior - ' + (switchNames[i] || ('Switch ' + (i + 1)));
        renderPo();
        document.getElementById('powerOnModal').style.display = 'flex';
    });
}

function renderPo() {
    const sel = powerOnVals[poIdx] || 0;
    const c = document.getElementById('powerOnOptions');
    c.innerHTML = '';
    for (let v = 0; v < 3; v++) {
        const r = document.createElement('div');
        r.className = 'poweron-option' + (v === sel ? ' selected' : '');
        r.innerHTML = `
            <input type="radio" name="po" value="${v}" ${v === sel ? 'checked' : ''} id="po${v}">
            <label for="po${v}">${PO_LABELS[v]}<span class="poweron-desc">${PO_DESC[v]}</span></label>
        `;
        c.appendChild(r);
        r.querySelector('input').addEventListener('change', () => setPo(poIdx, v));
    }
}

async function setPo(idx, val) {
    powerOnVals[idx] = val;
    try {
        await fetch(`${API_BASE}/api/poweron`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(powerOnVals)
        });
        renderPo();
    } catch (e) {
        console.error('Failed to set power-on behavior');
    }
}

// --- DOM event bindings ---
document.addEventListener('DOMContentLoaded', () => {
    // Schedule — open scheduler for selected switch
    document.getElementById('btnOpenSched').addEventListener('click', () => {
        const idx = parseInt(document.getElementById('schedSwitchSelect').value);
        openSchedule(idx);
    });
    document.getElementById('btnSchedAdd').addEventListener('click', addSchedule);
    document.getElementById('btnSchedCancel').addEventListener('click', closeSchedule);

    // Day buttons
    document.querySelectorAll('.day-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            const day = parseInt(btn.dataset.day);
            if (selectedDays & dayBit(day)) {
                selectedDays &= ~dayBit(day);
                btn.classList.remove('active');
            } else {
                selectedDays |= dayBit(day);
                btn.classList.add('active');
            }
        });
    });

    // WiFi
    document.getElementById('btnScan').addEventListener('click', scanWifi);
    document.getElementById('btnSaveWifi').addEventListener('click', saveWifi);
    document.getElementById('btnResetWifi').addEventListener('click', resetWifi);
    document.getElementById('wifiCardHeader').addEventListener('click', toggleWifiCollapse);

    // Populate SSID from scan selection
    document.getElementById('scanResults').addEventListener('change', function() {
        document.getElementById('wifiSsid').value = this.value;
    });

    // OTA
    document.getElementById('btnOta').addEventListener('click', startOta);

    // Restart
    document.getElementById('btnRestart').addEventListener('click', () => {
        if (confirm('Restart device?')) {
            fetch(`${API_BASE}/api/restart`, { method: 'POST' }).catch(e => {});
        }
    });

    // Factory Reset
    document.getElementById('btnFactoryReset').addEventListener('click', () => {
        if (confirm('FACTORY RESET — all settings, WiFi config, and switch names will be erased. Continue?')) {
            fetch(`${API_BASE}/api/factory_reset`, { method: 'POST' }).catch(e => {});
        }
    });

    // Power-on modal close
    document.getElementById('btnPowerOnClose').addEventListener('click', () => {
        document.getElementById('powerOnModal').style.display = 'none';
    });

    // Initial status fetch (for switch names used by schedule/power-on)
    fetchStatus();
});
