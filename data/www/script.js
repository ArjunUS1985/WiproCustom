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

    // Relays — incremental: only touch what changed
    const list = document.getElementById('relayList');
    data.relays.forEach((state, i) => {
        let div = list.children[i];
        if (!div) {
            // First render — create the element
            div = document.createElement('div');
            div.className = 'relay-item';
            div.innerHTML = `
                <div class="relay-left">
                    <span class="switch-name" data-idx="${i}"></span>
                </div>
                <div class="relay-controls">
                    <label class="toggle">
                        <input type="checkbox" data-idx="${i}">
                        <span class="slider"></span>
                    </label>
                </div>
            `;
            list.appendChild(div);

            div.querySelector('input').addEventListener('change', function () {
                setRelay(i, this.checked ? 1 : 0);
            });

            div.querySelector('.switch-name').addEventListener('click', () => editName(i));
        }
        // Update state — always run
        div.querySelector('.switch-name').textContent = switchNames[i] || 'Switch ' + (i + 1);
        const checkbox = div.querySelector('input');
        checkbox.checked = state === 1;
        div.querySelector('.toggle').classList.toggle('loading', loadingSw.has(i));
    });
    // Remove excess items if relay count shrinks
    while (list.children.length > data.relays.length) list.removeChild(list.lastChild);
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
