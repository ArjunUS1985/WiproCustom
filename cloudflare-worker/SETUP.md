# Cloudflare Worker + KV — Device Registration Setup

## Overview

A Cloudflare Worker that lets your BK7231T power strip register its local IP
whenever it connects to WiFi. You (or family) can then visit a public URL that
redirects to the device's local web UI — no need to remember the IP.

```
┌─────────────┐   GET /register   ┌──────────────────┐
│ BK7231T     │ ────────────────→ │ Cloudflare       │
│ (your home) │   ?token=...      │ Worker           │
│             │   &id=powerstrip  │                  │
│             │   &ip=192.168.x.x │  ┌──────────┐   │
└─────────────┘                   │  │ KV store │   │
                                  │  └──────────┘   │
┌─────────────┐   GET /device     │                  │
│ Parent/You  │ ────────────────→ │  → HTML page     │
│ (anywhere)  │   ?id=powerstrip  │  → JS redirect   │
│             │   &key=...        │  → http://IP     │
└─────────────┘                   └──────────────────┘
```

---

## Step 1 — Create KV Namespace

```bash
cd cloudflare-worker/
npx wrangler kv:namespace create DEVICES
```

This prints something like:

```
📦 Created KV namespace with id "abc123def456..."
```

Copy that ID. Open `wrangler.toml` and replace `YOUR_KV_NAMESPACE_ID_HERE`.

---

## Step 2 — Set Secrets

```bash
npx wrangler secret put WRITE_TOKEN
# → paste a strong random token (used by the device to authenticate)

npx wrangler secret put READ_TOKEN
# → paste a different strong random token (used by family to access the device)
```

> **Do NOT commit tokens to git.** They are stored encrypted in Cloudflare.

---

## Step 3 — Deploy the Worker

```bash
npx wrangler deploy
```

After deploy, note your worker URL:
```
https://powerstrip-registry.YOUR-SUBDOMAIN.workers.dev
```

---

## Step 4 — Configure Firmware

Open `src/cloudflare_registrar.cpp` and update the defaults at the top:

```cpp
#define CF_WORKER_HOST   "powerstrip-registry.YOUR-SUBDOMAIN.workers.dev"
#define CF_WRITE_TOKEN   "the-write-token-you-set-above"
#define CF_DEVICE_ID     "powerstrip-1"   // unique per device
```

Or call `configure()` from `main.cpp` at runtime if you prefer:

```cpp
cfReg.configure("powerstrip-registry.your-sub.workers.dev",
                "your-write-token",
                "powerstrip-1");
```

---

## Step 5 — Build & Flash

```bash
pio run -e bk7231t-ota -t upload --upload-port powerstrip.local
```

---

## Step 6 — Test

### Device registers on boot

Check the serial monitor after WiFi connects and NTP syncs:

```
CFReg: Registered powerstrip-1 @ 192.168.1.42 OK
```

### Access from anywhere

Open in any browser:

```
https://powerstrip-registry.YOUR-SUBDOMAIN.workers.dev/device?id=powerstrip-1&key=YOUR_READ_TOKEN
```

You'll see a redirect page → then get forwarded to the device's local web UI.

---

## Security Notes

| Measure | Where |
|---|---|
| RFC1918 IP validation | Worker (server-side + browser JS) |
| Separate read/write tokens | Cloudflare secrets |
| No unauthenticated KV access | Every endpoint validates token |
| No public device listing | No list/scan endpoint |

---

## File Reference

| File | Purpose |
|---|---|
| `cloudflare-worker/worker.js` | Worker logic — register + redirect endpoints |
| `cloudflare-worker/wrangler.toml` | Cloudflare config & KV binding |
| `src/cloudflare_registrar.h` | Firmware class declaration |
| `src/cloudflare_registrar.cpp` | Firmware registration implementation |
| `src/main.cpp` | Integration — triggers on NTP sync |
