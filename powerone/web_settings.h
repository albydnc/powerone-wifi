// Settings page, served from flash. Edit the HTML below directly.
#pragma once
#include <pgmspace.h>
static const char WEB_SETTINGS_PAGE[] PROGMEM = R"POWERONE_SET(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>Settings · Aurora Power One</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Crect width='16' height='16' rx='4' fill='%233e63dd'/%3E%3Cpath d='M9 2.5 4.5 9H8l-1 4.5L11.5 7H8l1-4.5Z' fill='%23fff'/%3E%3C/svg%3E">
<style>
:root {
  color-scheme: light dark;
  --bg: #f4f5f8;
  --card: #ffffff;
  --card-2: #f7f8fa;
  --line: #e5e7ee;
  --text: #151922;
  --muted: #5f6a7d;
  --faint: #98a2b3;
  --accent: #3e63dd;
  --ok: #12855a;
  --warn-bg: #fdf3e3;
  --warn-line: #f3d9b0;
  --warn: #a1540a;
  --bad: #b42318;
  --shadow: 0 1px 2px rgba(16, 24, 40, .04);
  --radius: 12px;
}
@media (prefers-color-scheme: dark) {
  :root {
    --bg: #0e1117;
    --card: #161a22;
    --card-2: #1b202a;
    --line: #262c39;
    --text: #e7eaf1;
    --muted: #98a2b5;
    --faint: #6c768a;
    --accent: #7c96ff;
    --ok: #45c58c;
    --warn-bg: #2c2114;
    --warn-line: #46341d;
    --warn: #f0a54a;
    --bad: #ff8078;
    --shadow: none;
  }
}
* { box-sizing: border-box; }
html, body { margin: 0; }
body {
  background: var(--bg);
  color: var(--text);
  font: 14px/1.45 ui-sans-serif, system-ui, -apple-system, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif;
  font-variant-numeric: tabular-nums;
  -webkit-font-smoothing: antialiased;
}
.wrap { max-width: 640px; margin: 0 auto; padding: 24px 20px 40px; }
.top { display: flex; align-items: flex-end; justify-content: space-between; gap: 12px 16px; flex-wrap: wrap; margin-bottom: 18px; }
h1 { font-size: 20px; font-weight: 650; letter-spacing: -.01em; margin: 0; line-height: 1.2; }
.sub { margin: 4px 0 0; color: var(--muted); font-size: 13px; }
.pill { display: inline-flex; align-items: center; padding: 6px 11px; border-radius: 999px; background: var(--card); border: 1px solid var(--line); font-size: 12.5px; color: var(--muted); text-decoration: none; white-space: nowrap; box-shadow: var(--shadow); }
a.pill:hover { color: var(--accent); border-color: var(--accent); }
.note { padding: 10px 14px; border-radius: 10px; border: 1px solid var(--warn-line); background: var(--warn-bg); color: var(--warn); font-size: 13px; margin-bottom: 14px; }
.card { background: var(--card); border: 1px solid var(--line); border-radius: var(--radius); box-shadow: var(--shadow); padding: 18px 20px 20px; margin-bottom: 16px; }
h2 { font-size: 13px; font-weight: 650; letter-spacing: .04em; text-transform: uppercase; color: var(--muted); margin: 0; }
label { display: block; margin: 16px 0 0; color: var(--muted); font-size: 13px; }
input {
  display: block; width: 100%; margin-top: 6px; padding: 9px 12px;
  border: 1px solid var(--line); border-radius: 10px; background: var(--card-2);
  color: var(--text); font: inherit;
}
input:focus { outline: 2px solid var(--accent); outline-offset: -1px; }
.hint { color: var(--faint); font-size: 12px; margin-top: 5px; }
.actions { display: flex; align-items: center; gap: 12px; margin-top: 20px; }
button {
  padding: 9px 18px; border: 0; border-radius: 10px; background: var(--accent);
  color: #fff; font: inherit; font-weight: 600; cursor: pointer;
}
button[disabled] { opacity: .6; cursor: default; }
#msg { font-size: 13px; }
#msg.ok { color: var(--ok); }
#msg.bad { color: var(--bad); }
</style>
</head>
<body>
<main class="wrap">
  <header class="top">
    <div>
      <h1>Settings</h1>
      <p class="sub">Wi-Fi and polling periods. Stored in flash, kept across reboots.</p>
    </div>
    <a class="pill" href="/">Dashboard</a>
  </header>

  <div class="note" id="ap" hidden>Reached over the setup access point. Saving still works; the device joins its Wi-Fi network after that.</div>

  <form id="form" novalidate>
    <div class="card">
      <h2>Wi-Fi</h2>
      <label>Network name (SSID)
        <input id="ssid" maxlength="32" autocomplete="off" spellcheck="false" required>
      </label>
      <label>Password
        <input id="pass" type="password" maxlength="64" autocomplete="new-password" placeholder="Stored, never read back">
        <div class="hint">Leave empty to keep the stored password. WPA2, 8&ndash;64 characters.</div>
      </label>
    </div>

    <div class="card">
      <h2>Polling</h2>
      <label>Fast period (seconds)
        <input id="fast" type="number" min="0.5" max="60" step="0.5" required>
        <div class="hint">State, power, grid, temperature and today's energy. One cycle reads about 10 RS485 registers; raise it if link errors grow.</div>
      </label>
      <label>Slow period (minutes)
        <input id="slow" type="number" min="1" max="1440" step="1" required>
        <div class="hint">Serial, part number, firmware and week/month/year/lifetime energy.</div>
      </label>
    </div>

    <div class="actions">
      <button id="save" type="submit">Save</button>
      <span id="msg"></span>
    </div>
  </form>
  <p class="sub">New Wi-Fi credentials apply immediately. If the device gets a new IP, the serial monitor prints it. Polling changes take effect within a second.</p>
</main>

<script>
(() => {
  'use strict';
  const $ = (id) => document.getElementById(id);
  let cfg = null;

  const msg = (text, bad) => {
    const m = $('msg');
    m.textContent = text;
    m.className = bad ? 'bad' : 'ok';
  };

  const load = async () => {
    try {
      const r = await fetch('/api/config');
      cfg = await r.json();
      $('ssid').value = cfg.ssid || '';
      $('fast').value = cfg.fastMs / 1000;
      $('slow').value = cfg.slowMs / 60;
      if (cfg.hasPass) $('pass').placeholder = 'Stored, never read back — type to replace';
      if (cfg.ap) $('ap').hidden = false;
    } catch (e) {
      msg('Cannot reach the device.', true);
    }
  };

  const save = async () => {
    const ssid = $('ssid').value.trim();
    if (!ssid) { msg('Network name is required.', true); return; }
    const fast = parseFloat($('fast').value);
    const slow = parseFloat($('slow').value);
    if (!isFinite(fast) || !isFinite(slow)) { msg('Fill in both polling periods.', true); return; }
    const body = { ssid: ssid, fastMs: Math.round(fast * 1000), slowMs: Math.round(slow * 60000) };
    if ($('pass').value) body.pass = $('pass').value;
    $('save').disabled = true;
    msg('Saving…');
    try {
      const r = await fetch('/api/config', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(body),
      });
      const j = await r.json();
      if (!r.ok) {
        msg(j.error || 'Rejected.', true);
      } else {
        cfg = j;
        $('ssid').value = j.ssid;
        $('pass').value = '';
        $('fast').value = j.fastMs / 1000;
        $('slow').value = j.slowMs / 60;
        msg('Saved.');
      }
    } catch (e) {
      msg('Save failed: device unreachable.', true);
    }
    $('save').disabled = false;
  };

  $('form').addEventListener('submit', (ev) => { ev.preventDefault(); save(); });
  load();
})();
</script>
</body>
</html>
)POWERONE_SET";
