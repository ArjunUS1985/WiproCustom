/* ================================================================
   Power Strip Web Portal — Main Page Script (Switches only)
   ================================================================ */

const API_BASE = '';
let switchNames = [];
const loadingSw = new Set();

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
        wifiBadge.textContent = `📶 ${data.ssid || 'WiFi'} (${data.rssi} dBm)`;
        wifiBadge.style.color = '#2ecc71';
    }

    // IP
    document.getElementById('ipAddress').textContent = data.ip;

    // Local time
    if (data.local_time) {
        document.getElementById('localTime').textContent = data.local_time;
    }

    // Store switch names
    switchNames = data.names || ['Switch 1', 'Switch 2', 'Switch 3', 'Switch 4'];

    // Relays
    const list = document.getElementById('relayList');
    list.innerHTML = '';
    data.relays.forEach((state, i) => {
        const div = document.createElement('div');
        div.className = 'relay-item';
        div.innerHTML = `
            <div class="relay-left">
                <span class="switch-name" data-idx="${i}">${switchNames[i] || 'Switch ' + (i + 1)}</span>
            </div>
            <div class="relay-controls">
                <label class="toggle ${loadingSw.has(i) ? 'loading' : ''}">
                    <input type="checkbox" ${state ? 'checked' : ''} data-idx="${i}">
                    <span class="slider"></span>
                </label>
            </div>
        `;
        list.appendChild(div);

        const checkbox = div.querySelector('input');
        checkbox.addEventListener('change', () => {
            setRelay(i, checkbox.checked ? 1 : 0);
        });

        // Inline name edit
        const nameEl = div.querySelector('.switch-name');
        nameEl.addEventListener('click', () => editName(i));
    });
}

// --- Name editing via popup ---
async function editName(idx) {
    const nn = prompt('Rename switch:', switchNames[idx]);
    if (!nn || !nn.trim() || nn.trim() === switchNames[idx]) return;
    switchNames[idx] = nn.trim();
    document.querySelectorAll('.switch-name').forEach((el, i) => {
        if (parseInt(el.dataset.idx) === idx) el.textContent = switchNames[idx];
    });
    try {
        await fetch(`${API_BASE}/api/names`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ names: switchNames })
        });
    } catch (e) {
        console.error('Failed to save name');
    }
}

// --- Relay control ---
async function setRelay(id, state) {
    loadingSw.add(id);
    try {
        await fetch(`${API_BASE}/api/relay`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ id, state })
        });
        await fetchStatus();
    } catch (e) {
        console.error('Failed to set relay');
    }
    loadingSw.delete(id);
    document.querySelectorAll('.toggle.loading').forEach(el => el.classList.remove('loading'));
}

async function setAll(state) {
    const ids = [0, 1, 2, 3];
    ids.forEach(i => loadingSw.add(i));
    document.getElementById('btnAllOn').disabled = true;
    document.getElementById('btnAllOff').disabled = true;
    try {
        await fetch(`${API_BASE}/api/all`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ state: state ? 1 : 0 })
        });
        await fetchStatus();
    } catch (e) {
        console.error('Failed to set all');
    }
    loadingSw.clear();
    document.getElementById('btnAllOn').disabled = false;
    document.getElementById('btnAllOff').disabled = false;
    document.querySelectorAll('.toggle.loading').forEach(el => el.classList.remove('loading'));
}

// --- DOM event bindings ---
document.addEventListener('DOMContentLoaded', () => {
    document.getElementById('btnAllOn').addEventListener('click', () => setAll(true));
    document.getElementById('btnAllOff').addEventListener('click', () => setAll(false));

    // Manual refresh button
    document.getElementById('btnRefresh').addEventListener('click', () => {
        fetchStatus();
    });

    // Initial fetch + poll every 5 seconds
    fetchStatus();
    setInterval(fetchStatus, 5000);
});
