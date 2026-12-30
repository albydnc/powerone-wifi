#!/usr/bin/env python3
"""Serve the dashboard (powerone/web_page.h) against a fake Aurora API for UI QA.

    python3 tools/mock_server.py --scenario sunny --time 14:20
    python3 tools/mock_server.py --scenario fault
    python3 tools/mock_server.py --scenario offline
    python3 tools/mock_server.py --scenario empty
    python3 tools/mock_server.py --scenario never

The JSON schema matches what the ESP32 firmware serves in powerone/web.cpp.
"""

import argparse
import json
import math
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB_PAGE_H = ROOT / "powerone" / "web_page.h"
WEB_SETTINGS_H = ROOT / "powerone" / "web_settings.h"
PAGE_OPEN = 'R"POWERONE_HTML('
PAGE_CLOSE = ')POWERONE_HTML"'
SET_OPEN = 'R"POWERONE_SET('
SET_CLOSE = ')POWERONE_SET"'

# Mirrors the firmware defaults and validation in powerone/settings.{h,cpp}.
CONFIG = {
    "ssid": "ExampleNet",
    "pass": "example-pass",
    "fastMs": 2000,
    "slowMs": 300000,
}
CONFIG_RANGES = {
    "fastMinMs": 500, "fastMaxMs": 60000,
    "slowMinMs": 60000, "slowMaxMs": 86400000,
}

LIMITS = {
    "goalWh": 12000,
    "vMin": 207.0,
    "vMax": 253.0,
    "fMin": 49.5,
    "fMax": 50.5,
    "tMax": 65.0,
}

DEVICE = {
    "model": "Aurora 3.0-3.6 kW outdoor",
    "pn": "PVI3K6",
    "serial": "104729",
    "fw": "1.0.9.0",
    "version": "ONNP",
}

STATE_OK = {
    "valid": True,
    "global": 6, "globalName": "Run",
    "inverter": 2, "inverterName": "Run",
    "dc1": 2, "dc1Name": "MPPT",
    "dc2": 2, "dc2Name": "MPPT",
    "alarm": 0, "alarmName": "No alarm",
}


def load_page(path: Path, open_marker: str, close_marker: str) -> bytes:
    """Extracts the HTML between the raw-string delimiters in a web_*.h file."""
    src = path.read_text(encoding="utf-8")
    start = src.index(open_marker) + len(open_marker)
    return src[start:src.index(close_marker, start)].encode("utf-8")


def config_json() -> bytes:
    return json.dumps({
        "ssid": CONFIG["ssid"],
        "hasPass": bool(CONFIG["pass"]),
        "fastMs": CONFIG["fastMs"],
        "slowMs": CONFIG["slowMs"],
        "defaults": {"fastMs": 2000, "slowMs": 300000},
        "ranges": CONFIG_RANGES,
        "ap": False,
    }).encode()


def config_save(body: bytes):
    """Applies a POST like the firmware; returns (code, payload bytes)."""
    try:
        patch = json.loads(body)
    except (ValueError, UnicodeDecodeError):
        return 400, json.dumps({"error": "malformed JSON body"}).encode()
    if not isinstance(patch, dict):
        return 400, json.dumps({"error": "malformed JSON body"}).encode()

    def bad(code, msg):
        return code, json.dumps({"error": msg}).encode()

    # Mirror the firmware: bool is not int, strings count UTF-8 bytes.
    def blen(s):
        return len(s.encode("utf-8"))

    for key, want in (("ssid", str), ("pass", str), ("fastMs", int), ("slowMs", int)):
        if key in patch and (isinstance(patch[key], bool) or not isinstance(patch[key], want)):
            return bad(400, "malformed JSON body")

    # Validate everything into a copy first, like applySettingsPatch; firmware
    # leaves gSettings untouched on rejection.
    nxt = dict(CONFIG)
    if "pass" in patch and patch["pass"]:
        p = patch["pass"]
        if not (8 <= blen(p) <= 64) or any(ord(c) < 0x20 or ord(c) == 0x7F for c in p):
            return bad(422, "Wi-Fi password must be 8-64 printable characters")
        nxt["pass"] = p
    if "ssid" in patch:
        s = patch["ssid"]
        if not s:
            return bad(422, "Wi-Fi network name is required")
        if not (1 <= blen(s) <= 32) or any(ord(c) < 0x20 or c in '"\\' for c in s):
            return bad(422, "SSID must be 1-32 characters without quotes or backslashes")
        nxt["ssid"] = s
    if not nxt["ssid"]:
        return bad(422, "Wi-Fi network name is required")
    if not nxt["pass"]:
        return bad(422, "Wi-Fi password is required")
    if "fastMs" in patch:
        nxt["fastMs"] = patch["fastMs"]
    if not CONFIG_RANGES["fastMinMs"] <= nxt["fastMs"] <= CONFIG_RANGES["fastMaxMs"]:
        return bad(422, "Fast poll period must be 0.5-60 s")
    if "slowMs" in patch:
        nxt["slowMs"] = patch["slowMs"]
    if not CONFIG_RANGES["slowMinMs"] <= nxt["slowMs"] <= CONFIG_RANGES["slowMaxMs"]:
        return bad(422, "Slow poll period must be 1-1440 min")
    CONFIG.clear()
    CONFIG.update(nxt)
    return 200, config_json()


def solar_watts(ts: float, peak: float = 1850.0) -> float:
    """Smooth bell curve 06:30-19:00 local, with deterministic cloud dips."""
    dt = datetime.fromtimestamp(ts)
    hour = dt.hour + dt.minute / 60.0
    if hour <= 6.5 or hour >= 19.0:
        return 0.0
    x = (hour - 6.5) / 12.5
    base = math.sin(math.pi * x) ** 1.3
    clouds = 1.0 - 0.12 * max(0.0, math.sin(hour * 2.7) * math.sin(hour * 0.9 + 0.4)) - 0.05 * max(0.0, math.sin(hour * 6.1))
    return max(0.0, peak * base * clouds)


def make_history(now_ts: int, peak: float = 1850.0, gap_from: int | None = None):
    start = ((now_ts - 86400) // 60) * 60
    points = []
    for t in range(start, now_ts + 1, 60):
        if gap_from is not None and t >= gap_from:
            continue
        points.append([t, int(round(solar_watts(t, peak)))])
    return points


def day_wh(points, now_ts: int) -> int:
    midnight = datetime.fromtimestamp(now_ts).replace(hour=0, minute=0, second=0, microsecond=0)
    t0 = int(midnight.timestamp())
    # each minute sample holds average watts for that minute
    total = sum(w for t, w in points if t >= t0)
    return int(round(total / 60.0))


def scenario_state(name: str, now_ts: int):
    now_dt = datetime.fromtimestamp(now_ts)
    if name == "sunny":
        points = make_history(now_ts)
        power = solar_watts(now_ts)
        state = {
            "site": "Aurora Power One",
            "online": True, "age": 1, "now": now_ts, "uptime": 183942, "address": 2,
            "device": dict(DEVICE),
            "state": dict(STATE_OK),
            "m": {
                "power": round(power, 1), "gridV": 231.2, "freq": 50.01, "temp": 44.2,
                "inV1": 352.4, "inI1": round(max(0.0, power / 340.0), 2),
                "inV2": 348.1, "inI2": round(max(0.0, power / 350.0), 2),
            },
            "e": {"day": day_wh(points, now_ts), "week": 38613, "month": 127450, "year": 1842350, "total": 12345678},
            "link": {"ok": 12480, "err": 0},
            "limits": dict(LIMITS),
            "history": {"interval": 60},
        }
        return state, points

    if name == "fault":
        points = make_history(now_ts, peak=420.0)
        power = solar_watts(now_ts, peak=420.0)
        st = dict(STATE_OK)
        st.update({"alarm": 19, "alarmName": "Over temperature"})
        state = {
            "site": "Aurora Power One",
            "online": True, "age": 2, "now": now_ts, "uptime": 90211, "address": 2,
            "device": dict(DEVICE),
            "state": st,
            "m": {
                "power": round(power, 1), "gridV": 258.4, "freq": 50.62, "temp": 71.4,
                "inV1": 342.0, "inI1": round(max(0.0, power / 330.0), 2),
                "inV2": 339.5, "inI2": round(max(0.0, power / 340.0), 2),
            },
            "e": {"day": day_wh(points, now_ts), "week": 38613, "month": 127450, "year": 1842350, "total": 12345678},
            "link": {"ok": 12480, "err": 3},
            "limits": dict(LIMITS),
            "history": {"interval": 60},
        }
        return state, points

    if name == "offline":
        points = make_history(now_ts, gap_from=now_ts - 300)
        state = {
            "site": "Aurora Power One",
            "online": False, "age": 301, "now": now_ts, "uptime": 183942, "address": 2,
            "device": dict(DEVICE),
            "state": dict(STATE_OK),
            "m": {
                "power": 1665.0, "gridV": 231.2, "freq": 50.01, "temp": 44.2,
                "inV1": 351.1, "inI1": 4.74, "inV2": 347.8, "inI2": 4.79,
            },
            "e": {"day": 9021, "week": 38613, "month": 127450, "year": 1842350, "total": 12345678},
            "link": {"ok": 12480, "err": 12},
            "limits": dict(LIMITS),
            "history": {"interval": 60},
        }
        return state, points

    if name == "empty":
        state = {
            "site": "Aurora Power One",
            "online": True, "age": 0, "now": now_ts, "uptime": 4, "address": 2,
            "device": {"model": "", "pn": "", "serial": "", "fw": "", "version": ""},
            "state": {"valid": True, "global": 1, "globalName": "Wait sun/grid", "inverter": 0,
                      "inverterName": "Stand by", "dc1": 0, "dc1Name": "DC/DC off",
                      "dc2": 0, "dc2Name": "DC/DC off", "alarm": 0, "alarmName": "No alarm"},
            "m": {"power": None, "gridV": None, "freq": None, "temp": None,
                  "inV1": None, "inI1": None, "inV2": None, "inI2": None},
            "e": {"day": None, "week": None, "month": None, "year": None, "total": None},
            "link": {"ok": 1, "err": 0},
            "limits": dict(LIMITS),
            "history": {"interval": 60},
        }
        return state, []

    if name == "never":
        state = {
            "site": "Aurora Power One",
            "online": False, "age": None, "now": now_ts, "uptime": 522, "address": 2,
            "device": {"model": "", "pn": "", "serial": "", "fw": "", "version": ""},
            "state": {"valid": False},
            "m": {"power": None, "gridV": None, "freq": None, "temp": None,
                  "inV1": None, "inI1": None, "inV2": None, "inI2": None},
            "e": {"day": None, "week": None, "month": None, "year": None, "total": None},
            "link": {"ok": 0, "err": 7},
            "limits": dict(LIMITS),
            "history": {"interval": 60},
        }
        return state, []

    raise SystemExit("unknown scenario: " + name)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=8080)
    ap.add_argument("--scenario", default="sunny", choices=["sunny", "fault", "offline", "empty", "never"])
    ap.add_argument("--time", default="14:20", help="local HH:MM used as 'now' (default 14:20)")
    args = ap.parse_args()

    hour, minute = (int(x) for x in args.time.split(":"))
    now_dt = datetime.now().replace(hour=hour, minute=minute, second=0, microsecond=0)
    now_ts = int(now_dt.timestamp())
    state, points = scenario_state(args.scenario, now_ts)
    state_json = json.dumps(state).encode()
    page = load_page(WEB_PAGE_H, PAGE_OPEN, PAGE_CLOSE)
    settings_page = load_page(WEB_SETTINGS_H, SET_OPEN, SET_CLOSE)
    history_json = json.dumps({"interval": 60, "points": points}).encode()

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *a):
            pass

        def _send(self, code, ctype, body):
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            path = self.path.split("?", 1)[0]
            if path in ("/", "/index.html"):
                self._send(200, "text/html; charset=utf-8", page)
            elif path == "/settings":
                self._send(200, "text/html; charset=utf-8", settings_page)
            elif path in ("/api/state", "/status"):
                self._send(200, "application/json", state_json)
            elif path == "/api/history":
                self._send(200, "application/json", history_json)
            elif path == "/api/config":
                self._send(200, "application/json", config_json())
            elif path == "/favicon.ico":
                self._send(204, "text/plain", b"")
            else:
                self._send(404, "text/plain", b"Not found")

        def do_POST(self):
            path = self.path.split("?", 1)[0]
            if path != "/api/config":
                self._send(404, "text/plain", b"Not found")
                return
            media = self.headers.get("Content-Type", "").split(";", 1)[0].strip().lower()
            if media != "application/json":
                self._send(415, "application/json", json.dumps({"error": "Content-Type must be application/json"}).encode())
                return
            body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
            code, payload = config_save(body)
            self._send(code, "application/json", payload)

    srv = ThreadingHTTPServer((args.host, args.port), Handler)
    print(f"mock {args.scenario} @ {args.time} -> http://{args.host}:{args.port}/")
    srv.serve_forever()


if __name__ == "__main__":
    main()
