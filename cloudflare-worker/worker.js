/**
 * Cloudflare Worker — BK7231T Device Registration Service
 *
 * Endpoints:
 *   GET /register?token=WRITE_TOKEN&id=DEVICE_ID&ip=LOCAL_IP
 *   GET /device?id=DEVICE_ID&key=READ_TOKEN
 *
 * KV Namespace: DEVICES
 *   key   = DEVICE_ID  (string)
 *   value = LOCAL_IP   (string, e.g. "192.168.1.42")
 */

// ── RFC1918 validation ──────────────────────────────────────────────
function isRfc1918(ip) {
  // Normalize: strip leading/trailing whitespace and port suffixes
  ip = ip.trim().replace(/:\d+$/, '');

  const parts = ip.split('.');
  if (parts.length !== 4) return false;
  if (parts.some(p => isNaN(p) || p === '')) return false;
  if (parts.some(p => { const n = parseInt(p, 10); return n < 0 || n > 255; })) return false;

  const o1 = parseInt(parts[0], 10);
  const o2 = parseInt(parts[1], 10);

  // 10.0.0.0/8
  if (o1 === 10) return true;
  // 172.16.0.0/12
  if (o1 === 172 && o2 >= 16 && o2 <= 31) return true;
  // 192.168.0.0/16
  if (o1 === 192 && o2 === 168) return true;

  return false;
}

// ── HTML redirect page ──────────────────────────────────────────────
function redirectPage(ip, deviceId) {
  return `<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Redirecting to ${deviceId}...</title>
  <style>
    body { font-family: -apple-system, system-ui, sans-serif; display: flex;
           justify-content: center; align-items: center; min-height: 100vh;
           margin: 0; background: #f5f5f5; }
    .card { background: white; padding: 2rem; border-radius: 12px;
            box-shadow: 0 2px 12px rgba(0,0,0,0.1); text-align: center; max-width: 400px; }
    .spinner { border: 3px solid #eee; border-top-color: #2563eb; border-radius: 50%;
               width: 32px; height: 32px; animation: spin .8s linear infinite;
               margin: 1rem auto; }
    @keyframes spin { to { transform: rotate(360deg); } }
    .error { color: #dc2626; }
    a { color: #2563eb; }
  </style>
</head>
<body>
  <div class="card">
    <h2>Connecting to ${deviceId}</h2>
    <div id="status">
      <p>Redirecting to <strong>http://${ip}</strong>...</p>
      <div class="spinner"></div>
    </div>
    <div id="error" class="error" style="display:none">
      <p>⚠️ Invalid device address.</p>
      <p><a href="javascript:location.reload()">Retry</a></p>
    </div>
  </div>
  <script>
    (function() {
      // Double-check RFC1918 in the browser too
      const ip = "${ip}";
      const parts = ip.split('.');
      if (parts.length !== 4) { showError(); return; }
      const o1 = parseInt(parts[0], 10);
      const o2 = parseInt(parts[1], 10);
      const valid = o1 === 10 || (o1 === 172 && o2 >= 16 && o2 <= 31) || (o1 === 192 && o2 === 168);
      if (!valid) { showError(); return; }
      setTimeout(() => { window.location.href = 'http://' + ip; }, 1500);
      function showError() {
        document.getElementById('status').style.display = 'none';
        document.getElementById('error').style.display = 'block';
      }
    })();
  </script>
</body>
</html>`;
}

// ── Error HTML ──────────────────────────────────────────────────────
function errorPage(title, message) {
  return `<!DOCTYPE html>
<html lang="en">
<head><meta charset="UTF-8"><title>${title}</title>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<style>
  body { font-family: -apple-system, system-ui, sans-serif; display: flex;
         justify-content: center; align-items: center; min-height: 100vh;
         margin: 0; background: #f5f5f5; }
  .card { background: white; padding: 2rem; border-radius: 12px;
           box-shadow: 0 2px 12px rgba(0,0,0,0.1); text-align: center; max-width: 400px; }
  h2 { color: #dc2626; }
  a { color: #2563eb; }
</style></head>
<body><div class="card">
  <h2>${title}</h2>
  <p>${message}</p>
</div></body></html>`;
}

// ── Request handler ─────────────────────────────────────────────────
addEventListener('fetch', event => {
  event.respondWith(handleRequest(event.request));
});

async function handleRequest(request) {
    const url = new URL(request.url);
    const path = url.pathname;

    // ── CORS headers ──
    const corsHeaders = {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'GET, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type',
    };

    if (request.method === 'OPTIONS') {
      return new Response(null, { status: 204, headers: corsHeaders });
    }

    // ════════════════════════════════════════════════════════════════
    //  GET /register — device calls this to register its IP
    // ════════════════════════════════════════════════════════════════
    if (path === '/register' && request.method === 'GET') {
      const token = url.searchParams.get('token');
      const deviceId = url.searchParams.get('id');
      const deviceIp = url.searchParams.get('ip');

      // Validate write token
      if (!token || token !== WRITE_TOKEN) {
        return new Response('Unauthorized', { status: 401, headers: corsHeaders });
      }

      // Validate required params
      if (!deviceId || !deviceIp) {
        return new Response('Missing id or ip parameter', { status: 400, headers: corsHeaders });
      }

      // Validate RFC1918
      if (!isRfc1918(deviceIp)) {
        return new Response('IP must be a private (RFC1918) address', { status: 400, headers: corsHeaders });
      }

      // Store in KV
      await DEVICES.put(deviceId, deviceIp);
      return new Response(`OK: ${deviceId} @ ${deviceIp}`, { status: 200, headers: corsHeaders });
    }

    // ════════════════════════════════════════════════════════════════
    //  GET /device — parent accesses this to reach the device UI
    // ════════════════════════════════════════════════════════════════
    if (path === '/device' && request.method === 'GET') {
      const key = url.searchParams.get('key');
      const deviceId = url.searchParams.get('id');

      // Validate read token
      if (!key || key !== READ_TOKEN) {
        return new Response(errorPage('Unauthorized', 'Invalid or missing access key.'),
          { status: 401, headers: { ...corsHeaders, 'Content-Type': 'text/html; charset=utf-8' } });
      }

      if (!deviceId) {
        return new Response(errorPage('Bad Request', 'Missing device ID.'),
          { status: 400, headers: { ...corsHeaders, 'Content-Type': 'text/html; charset=utf-8' } });
      }

      // Fetch IP from KV
      const ip = await DEVICES.get(deviceId);

      if (!ip) {
        return new Response(errorPage('Device Not Found', `No registration found for "${deviceId}".<br>Make sure the device is powered on and connected to WiFi.`),
          { status: 404, headers: { ...corsHeaders, 'Content-Type': 'text/html; charset=utf-8' } });
      }

      // Server-side RFC1918 validation before serving redirect page
      if (!isRfc1918(ip)) {
        return new Response(errorPage('Security Blocked', `Stored IP for "${deviceId}" is not a private address. Registration may be corrupted.`),
          { status: 400, headers: { ...corsHeaders, 'Content-Type': 'text/html; charset=utf-8' } });
      }

      // Serve HTML page that validates again in browser then redirects
      return new Response(redirectPage(ip, deviceId), {
        status: 200,
        headers: { ...corsHeaders, 'Content-Type': 'text/html; charset=utf-8' },
      });
    }

    // ════════════════════════════════════════════════════════════════
    //  404 — catch-all
    // ════════════════════════════════════════════════════════════════
    return new Response(errorPage('Not Found', 'Available endpoints:<br><code>/register</code> — device registration<br><code>/device</code> — access device UI'),
      { status: 404, headers: { ...corsHeaders, 'Content-Type': 'text/html; charset=utf-8' } });
}
