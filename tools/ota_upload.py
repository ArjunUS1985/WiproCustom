#!/usr/bin/env python3
"""
PlatformIO OTA upload script for LibreTiny BK7231T.
Uploads a UF2 firmware file to the device's web OTA endpoint.

Usage via platformio.ini:
    upload_protocol = custom
    upload_command = python3 tools/ota_upload.py --port "${UPLOAD_PORT}" --file "${SOURCE}"

Direct usage:
    python3 tools/ota_upload.py --port 192.168.4.1 --file .pio/build/bk7231t/firmware.uf2
"""

import sys
import os
import argparse
import time

try:
    import requests
except ImportError:
    print("ERROR: 'requests' library not found. Install with: pip install requests")
    sys.exit(1)


def upload_firmware(ip, filepath, timeout=120):
    """Upload UF2 firmware to device via HTTP POST."""

    if not os.path.isfile(filepath):
        print(f"ERROR: Firmware file not found: {filepath}")
        sys.exit(1)

    filesize = os.path.getsize(filepath)
    url = f"http://{ip}/api/ota"

    print(f"OTA Upload")
    print(f"  Target:   {url}")
    print(f"  File:     {filepath}")
    print(f"  Size:     {filesize:,} bytes ({filesize/1024:.1f} KB)")
    print()

    with open(filepath, "rb") as f:
        start = time.time()
        try:
            resp = requests.post(
                url,
                files={"firmware": (os.path.basename(filepath), f, "application/octet-stream")},
                timeout=timeout,
            )
        except requests.exceptions.ConnectionError as e:
            print(f"ERROR: Cannot connect to {ip}:80")
            print(f"  Make sure the device is powered on and reachable.")
            print(f"  Details: {e}")
            sys.exit(1)
        except requests.exceptions.Timeout:
            print(f"ERROR: Upload timed out after {timeout}s")
            print(f"  The file may be too large or the connection is slow.")
            sys.exit(1)
        except requests.exceptions.RequestException as e:
            print(f"ERROR: Request failed: {e}")
            sys.exit(1)

    elapsed = time.time() - start

    if resp.status_code == 200:
        data = resp.json()
        if data.get("rebooting"):
            print(f"  Upload complete ({elapsed:.1f}s)")
            print(f"  Device is rebooting into new firmware...")
            print(f"  OK")
            return True
        print(f"  Upload complete but unexpected response: {data}")
        return True
    else:
        print(f"ERROR: Server returned HTTP {resp.status_code}")
        print(f"  Response: {resp.text}")
        sys.exit(1)


def main():
    parser = argparse.ArgumentParser(description="OTA firmware upload for LibreTiny devices")
    parser.add_argument("--port", required=True, help="Device IP address (e.g. 192.168.4.1)")
    parser.add_argument("--file", required=True, help="Path to UF2 firmware file")
    parser.add_argument("--timeout", type=int, default=120, help="Upload timeout in seconds")
    args = parser.parse_args()

    # PlatformIO passes --upload-port as --port, and the IP might have http:// prefix
    ip = args.port.replace("http://", "").replace("https://", "").strip()

    upload_firmware(ip, args.file, args.timeout)


if __name__ == "__main__":
    main()
