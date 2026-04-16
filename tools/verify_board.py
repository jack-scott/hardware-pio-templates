#!/usr/bin/env python3
"""
verify_board.py — Flash and verify a board is alive and correctly identified.

Usage:
    python tools/verify_board.py [--port /dev/ttyUSB0] [--env ttgo-t-camera-plus] [--no-flash]

The script:
  1. Flashes the diagnostic firmware (unless --no-flash)
  2. Connects to serial and triggers a diagnostic dump via '?'
  3. Parses and prints results
  4. Exits 0 on pass, 1 on failure
"""

import argparse
import glob
import subprocess
import sys
import time

try:
    import serial
except ImportError:
    print("ERROR: pyserial not installed. Run: pip install pyserial")
    sys.exit(1)


# ─── Port discovery ───────────────────────────────────────────────────────────

def find_port():
    candidates = glob.glob("/dev/ttyUSB*") + glob.glob("/dev/ttyACM*")
    if not candidates:
        return None
    return sorted(candidates)[0]


# ─── Flash ────────────────────────────────────────────────────────────────────

def flash(env, port, manual_boot=False):
    if manual_boot:
        input(f"\n  Hold BOOT and press RST on the board, then press Enter here to start upload... ")

    print(f"Flashing env '{env}' to {port}...")
    cmd = ["pio", "run", "-e", env, "--target", "upload", "--upload-port", port]
    result = subprocess.run(cmd, capture_output=False)
    if result.returncode != 0:
        print()
        print("Flash failed. If you see 'Wrong boot mode detected', the board needs")
        print("manual boot mode entry. Re-run with --manual-boot:")
        print(f"  python tools/verify_board.py --env {env} --manual-boot")
        sys.exit(1)
    print("Flash OK\n")
    time.sleep(1.5)  # let the board boot


# ─── Serial query ─────────────────────────────────────────────────────────────

def query_board(port, baud=115200, timeout=6.0):
    print(f"Connecting to {port} at {baud} baud...")
    s = serial.Serial(port, baud, timeout=0.2, dsrdtr=False, rtscts=False)
    time.sleep(0.3)

    # Drain any pending output
    s.read(4096)

    # Request diagnostics
    print("Sending '?' to trigger diagnostic dump...")
    s.write(b"?")
    s.flush()

    # Collect response until we see DIAG END or timeout
    raw = b""
    deadline = time.time() + timeout
    while time.time() < deadline:
        chunk = s.read(512)
        if chunk:
            raw += chunk
            if b"--- DIAG END ---" in raw:
                break
    s.close()
    return raw.decode("utf-8", errors="replace")


# ─── Parse ────────────────────────────────────────────────────────────────────

def parse_diag(text):
    """Extract key:value pairs from the DIAG BEGIN/END block."""
    result = {}
    in_block = False
    for line in text.splitlines():
        line = line.strip()
        if "--- DIAG BEGIN ---" in line:
            in_block = True
            continue
        if "--- DIAG END ---" in line:
            in_block = False
            continue
        if in_block and ":" in line:
            key, _, val = line.partition(":")
            result[key.strip()] = val.strip()
        # I2C scan lines start with 0x
        if in_block and line.startswith("0x"):
            parts = line.split(None, 1)
            addr = parts[0]
            name = parts[1] if len(parts) > 1 else "unknown"
            result.setdefault("i2c_devices", {})[addr] = name
    return result


# ─── Checks ───────────────────────────────────────────────────────────────────

def run_checks(data, env):
    failures = []

    def check(label, condition, detail=""):
        if condition:
            print(f"  PASS  {label}")
        else:
            print(f"  FAIL  {label}{f'  ({detail})' if detail else ''}")
            failures.append(label)

    print("\n=== Verification Results ===")

    check("board name present", "board" in data,
          f"got: {data.get('board', 'missing')}")

    if "chip" in data:
        print(f"  INFO  chip:       {data['chip']}")
    if "cpu_mhz" in data:
        print(f"  INFO  cpu_mhz:    {data['cpu_mhz']}")
    if "flash_kb" in data:
        print(f"  INFO  flash_kb:   {data['flash_kb']}")
    if "free_heap" in data:
        check("heap > 100 KB",
              int(data["free_heap"]) > 100_000,
              f"free_heap={data['free_heap']}")

    psram_kb = int(data.get("psram_kb", "0"))
    if psram_kb > 0:
        print(f"  INFO  psram_kb:   {psram_kb}")
        check("PSRAM accessible", int(data.get("free_psram", "0")) > 0)

    i2c = data.get("i2c_devices", {})
    if i2c:
        print(f"  INFO  I2C devices found: {len(i2c)}")
        for addr, name in i2c.items():
            print(f"          {addr}  {name}")
    else:
        print("  INFO  I2C devices: none found")

    display = data.get("display", "")
    if display:
        print(f"  INFO  display:    {display}")
        check("display initialised OK", "OK" in display, display)

    print()
    if failures:
        print(f"RESULT: FAILED ({len(failures)} check(s) failed)")
        return False
    print("RESULT: PASSED")
    return True


# ─── Main ─────────────────────────────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(description="Flash and verify a PIO board")
    parser.add_argument("--port", help="Serial port (auto-detected if omitted)")
    parser.add_argument("--env", default="ttgo-t-camera-plus",
                        help="PlatformIO environment name (default: ttgo-t-camera-plus)")
    parser.add_argument("--no-flash", action="store_true",
                        help="Skip flashing, just query the board")
    parser.add_argument("--manual-boot", action="store_true",
                        help="Pause before upload to let you manually enter boot mode (hold BOOT + press RST)")
    args = parser.parse_args()

    port = args.port or find_port()
    if not port:
        print("ERROR: no serial port found. Plug in the board or pass --port")
        sys.exit(1)
    print(f"Using port: {port}")

    if not args.no_flash:
        flash(args.env, port, manual_boot=args.manual_boot)

    text = query_board(port)

    if not text or "DIAG BEGIN" not in text:
        print("\nERROR: no diagnostic response received.")
        print("Raw output:")
        print(text[:500] if text else "(empty)")
        print("\nTip: try --no-flash if the board is already running the diagnostic sketch")
        sys.exit(1)

    data = parse_diag(text)
    ok = run_checks(data, args.env)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
