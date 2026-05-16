/* ================================================================
   Power Strip Web Portal — Client-side Script
   ================================================================ */

const API_BASE = '';

// --- Status polling ---
async function fetchStatus() {
    try {
        const res = await fetch(`${API_BASE}/api/status`);
        const data = await res.json();
        updateStatus(data);
    } catch (e) {
        document.getElementById('wifiStatus').textContent = 'Offline';
    }
}

function updateStatus(data) {
    // WiFi badge
    const wifiBadge = document.getElementById('wifiStatus');
    if (data.wifi === 'ap') {
        wifiBadge.textContent = '🔓 AP Mode';
        wifiBadge.style.color = '#e67e22';
    } else {
        wifiBadge.textContent = `📶 Connected (${data.rssi} dBm)`;
        wifiBadge.style.color = '#2ecc71';
    }

    // IP
    document.getElementById('ipAddress').textContent = data.ip;

    // Relays
    const list = document.getElementById('relayList');
    list.innerHTML = '';
    const labels = ['Switch 1', 'Switch 2', 'Switch 3', 'Switch 4'];
    data.relays.forEach((state, i) => {
        const div = document.createElement('div');
        div.className = 'relay-item';
        div.innerHTML = `
            <span class="relay-label">${labels[i]}</span>
            <label class="toggle">
                <input type="checkbox" ${state ? 'checked' : ''} data-idx="${i}">
                <span class="slider"></span>
            </label>
        `;
        list.appendChild(div);

        // Bind toggle event
        const checkbox = div.querySelector('input');
        checkbox.addEventListener('change', () => {
            setRelay(i, checkbox.checked ? 1 : 0);
        });
    });
}

// --- Relay control ---
async function setRelay(id, state) {
    await fetch(`${API_BASE}/api/relay`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ id, state })
    });
}

async function setAll(state) {
    await fetch(`${API_BASE}/api/all`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ state: state ? 1 : 0 })
    });
    fetchStatus();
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

// --- Save WiFi ---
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
        if (data.rebooting) {
            document.getElementById('wifiStatus').textContent = 'Rebooting...';
        }
    } catch (e) {
        alert('Failed to save WiFi config');
    }
}

// --- Reset WiFi ---
async function resetWifi() {
    if (!confirm('Clear WiFi config and enter AP mode?')) return;
    try {
        const res = await fetch(`${API_BASE}/api/reset`, { method: 'POST' });
        const data = await res.json();
        if (data.rebooting) {
            document.getElementById('wifiStatus').textContent = 'Rebooting...';
        }
    } catch (e) {
        alert('Failed to reset WiFi');
    }
}

// --- OTA ---
let otaFileData = null;

document.getElementById('otaFile').addEventListener('change', function(e) {
    otaFileData = e.target.files[0];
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
        // Use XMLHttpRequest for upload progress tracking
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

// --- Event bindings ---
document.addEventListener('DOMContentLoaded', () => {
    // All On / All Off
    document.getElementById('btnAllOn').addEventListener('click', () => setAll(true));
    document.getElementById('btnAllOff').addEventListener('click', () => setAll(false));

    // WiFi
    document.getElementById('btnScan').addEventListener('click', scanWifi);
    document.getElementById('btnSaveWifi').addEventListener('click', saveWifi);
    document.getElementById('btnResetWifi').addEventListener('click', resetWifi);

    // OTA
    document.getElementById('btnOta').addEventListener('click', startOta);

    // Populate SSID from scan selection
    document.getElementById('scanResults').addEventListener('change', function() {
        document.getElementById('wifiSsid').value = this.value;
    });

    // Start status polling
    fetchStatus();
    setInterval(fetchStatus, 2000);
});
