// Dashboard page, served from flash. Edit the HTML below directly.
#pragma once
#include <pgmspace.h>
static const char WEB_PAGE[] PROGMEM = R"POWERONE_HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>Aurora Power One</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Crect width='16' height='16' rx='4' fill='%233e63dd'/%3E%3Cpath d='M9 2.5 4.5 9H8l-1 4.5L11.5 7H8l1-4.5Z' fill='%23fff'/%3E%3C/svg%3E">
<style>
:root {
  color-scheme: light dark;
  --bg: #f4f5f8;
  --card: #ffffff;
  --card-2: #f7f8fa;
  --line: #e5e7ee;
  --line-soft: #eef0f4;
  --text: #151922;
  --muted: #5f6a7d;
  --faint: #98a2b3;
  --accent: #3e63dd;
  --accent-soft: #e9eefe;
  --energy: #12855a;
  --energy-soft: #e3f5ec;
  --energy-track: #e6f1eb;
  --ok: #12855a;
  --warn: #a1540a;
  --warn-bg: #fdf3e3;
  --warn-line: #f3d9b0;
  --bad: #b42318;
  --bad-bg: #fdecea;
  --bad-line: #f5c6c0;
  --grid: #eceef3;
  --tip-bg: #1c2230;
  --tip-text: #ffffff;
  --shadow: 0 1px 2px rgba(16, 24, 40, .04);
  --radius: 12px;
}
@media (prefers-color-scheme: dark) {
  :root {
    --bg: #0e1117;
    --card: #161a22;
    --card-2: #1b202a;
    --line: #262c39;
    --line-soft: #1f2530;
    --text: #e7eaf1;
    --muted: #98a2b5;
    --faint: #6c768a;
    --accent: #7c96ff;
    --accent-soft: #1c2645;
    --energy: #45c58c;
    --energy-soft: #143124;
    --energy-track: #1d2e27;
    --ok: #45c58c;
    --warn: #f0a54a;
    --warn-bg: #2c2114;
    --warn-line: #46341d;
    --bad: #ff8078;
    --bad-bg: #311a1a;
    --bad-line: #4d2a28;
    --grid: #232a36;
    --tip-bg: #f0f2f8;
    --tip-text: #10131a;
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
.wrap { max-width: 1280px; margin: 0 auto; padding: 24px 24px 40px; }

/* header */
.top { display: flex; align-items: flex-end; justify-content: space-between; gap: 12px 16px; flex-wrap: wrap; margin-bottom: 18px; }
h1 { font-size: 20px; font-weight: 650; letter-spacing: -.01em; margin: 0; line-height: 1.2; }
.sub { margin: 4px 0 0; color: var(--muted); font-size: 13px; min-height: 19px; }
.pill { display: inline-flex; align-items: center; gap: 7px; padding: 6px 11px; border-radius: 999px; background: var(--card); border: 1px solid var(--line); font-size: 12.5px; color: var(--muted); white-space: nowrap; box-shadow: var(--shadow); }
.topright { display: flex; align-items: center; gap: 8px; }
a.pill { text-decoration: none; }
a.pill:hover { color: var(--accent); border-color: var(--accent); }
.dot { width: 7px; height: 7px; border-radius: 50%; background: var(--faint); flex: none; }
.pill[data-tone="ok"] .dot { background: var(--ok); }
.pill[data-tone="warn"] { background: var(--warn-bg); border-color: var(--warn-line); color: var(--warn); }
.pill[data-tone="warn"] .dot { background: var(--warn); }
.pill[data-tone="bad"] { background: var(--bad-bg); border-color: var(--bad-line); color: var(--bad); }
.pill[data-tone="bad"] .dot { background: var(--bad); }

/* problems */
.problems { display: grid; gap: 8px; margin-bottom: 14px; }
.problem { display: grid; grid-template-columns: 16px minmax(0, 1fr) auto; align-items: center; gap: 3px 10px; padding: 10px 14px; border-radius: 10px; border: 1px solid var(--warn-line); background: var(--warn-bg); font-size: 13.5px; }
.problem.bad { border-color: var(--bad-line); background: var(--bad-bg); }
.problem .picon { color: var(--warn); display: grid; place-items: center; }
.problem.bad .picon { color: var(--bad); }
.problem .picon svg { width: 16px; height: 16px; display: block; }
.problem .pmain { display: flex; flex-wrap: wrap; align-items: baseline; gap: 2px 8px; min-width: 0; }
.problem .ptitle { font-weight: 600; color: var(--text); }
.problem .pdetail { color: var(--muted); font-size: 12.5px; }
.problem .pact { color: var(--muted); font-size: 12.5px; white-space: nowrap; }
@media (max-width: 620px) {
  .problem { grid-template-columns: 16px minmax(0, 1fr); }
  .problem .pact { grid-column: 2; white-space: normal; }
}

/* cards */
.card { background: var(--card); border: 1px solid var(--line); border-radius: var(--radius); box-shadow: var(--shadow); min-width: 0; }
.card-head { display: flex; align-items: center; justify-content: space-between; gap: 10px 12px; padding: 15px 16px 0; flex-wrap: wrap; }
.card-head h2 { margin: 0; font-size: 13px; font-weight: 600; letter-spacing: .005em; }

/* KPI row */
.kpis { display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 14px; margin-bottom: 14px; }
@media (max-width: 1023px) { .kpis { grid-template-columns: repeat(2, minmax(0, 1fr)); } }
@media (max-width: 319px) { .kpis { grid-template-columns: 1fr; } }
.kpi { padding: 14px 16px 14px; display: flex; flex-direction: column; min-height: 120px; }
.kpi-top { display: flex; align-items: center; justify-content: space-between; gap: 8px; margin-bottom: 9px; }
.label { font-size: 12px; font-weight: 550; color: var(--muted); }
.ico { width: 26px; height: 26px; border-radius: 7px; display: grid; place-items: center; flex: none; }
.ico svg { width: 15px; height: 15px; display: block; }
.ico.blue { background: var(--accent-soft); color: var(--accent); }
.ico.green { background: var(--energy-soft); color: var(--energy); }
.kpi .big { font-size: 27px; line-height: 1.15; font-weight: 650; letter-spacing: -.02em; margin: 0 0 6px; white-space: nowrap; }
.kpi .big .u { font-size: 15px; font-weight: 550; color: var(--muted); letter-spacing: 0; }
.kpi .base { font-size: 12.5px; color: var(--muted); margin-top: auto; line-height: 1.35; }
.warn-text { color: var(--warn) !important; }
.bar { height: 3px; border-radius: 3px; background: var(--energy-track); overflow: hidden; margin-top: 9px; }
.bar > i { display: block; height: 100%; width: 0; border-radius: 3px; background: var(--energy); transition: width .35s ease; }
.bar[hidden] { display: none; }

/* main row */
.main { display: grid; grid-template-columns: minmax(0, 1.9fr) minmax(270px, 1fr); gap: 14px; margin-bottom: 14px; align-items: stretch; }
@media (max-width: 899px) { .main { grid-template-columns: 1fr; } }
.chart-card { display: flex; flex-direction: column; }
.seg { display: inline-flex; background: var(--card-2); border: 1px solid var(--line); border-radius: 8px; padding: 2px; gap: 2px; }
.seg button { appearance: none; border: 0; background: transparent; color: var(--muted); font: inherit; font-size: 12px; font-weight: 550; padding: 4px 10px; border-radius: 6px; cursor: pointer; line-height: 1.4; }
.seg button[aria-pressed="true"] { background: var(--card); color: var(--text); box-shadow: 0 1px 2px rgba(16, 24, 40, .08), 0 0 0 1px var(--line); }
.seg button:focus-visible { outline: 2px solid var(--accent); outline-offset: 1px; }
.chart { position: relative; padding: 10px 8px 8px 8px; flex: 1; }
#chart { display: block; width: 100%; height: 246px; touch-action: pan-y; }
@media (max-width: 639px) { #chart { height: 204px; } }
.chart text { font-family: inherit; }
.grid-line { stroke: var(--grid); stroke-width: 1; }
.axis-text { fill: var(--muted); font-size: 11px; }
.series-area { fill: var(--accent); opacity: .10; }
.series-line { fill: none; stroke: var(--accent); stroke-width: 2; stroke-linejoin: round; stroke-linecap: round; }
.now-line { stroke: var(--muted); stroke-width: 1; stroke-dasharray: 3 4; opacity: .45; }
.now-dot { fill: var(--accent); stroke: var(--card); stroke-width: 1.5; }
.hover-line { stroke: var(--muted); stroke-width: 1; opacity: .55; }
.hover-dot { fill: var(--accent); stroke: var(--card); stroke-width: 1.5; }
.empty { position: absolute; inset: 0; display: grid; place-items: center; color: var(--muted); font-size: 13px; text-align: center; padding: 0 24px 14px; pointer-events: none; }
.empty[hidden] { display: none; }
.tip { position: absolute; left: 0; top: 0; z-index: 2; pointer-events: none; background: var(--tip-bg); color: var(--tip-text); border-radius: 8px; padding: 7px 10px 8px; min-width: 74px; box-shadow: 0 6px 20px rgba(0, 0, 0, .18); transform: translate(-50%, -100%); }
.tip[hidden] { display: none; }
.tip .tv { font-size: 16px; font-weight: 650; line-height: 1.15; white-space: nowrap; }
.tip .tt { font-size: 11px; opacity: .72; margin-top: 2px; white-space: nowrap; }

/* status + detail rows */
.status-card { display: flex; flex-direction: column; }
.clear { display: flex; align-items: center; gap: 8px; margin: 12px 16px 6px; padding: 9px 12px; border-radius: 8px; background: var(--card-2); color: var(--muted); font-size: 13px; }
.clear .dot { background: var(--ok); }
.rows { margin: 0; padding: 4px 16px 12px; }
.status-card .rows { margin-top: 4px; }
.rows > div { display: flex; justify-content: space-between; align-items: baseline; gap: 12px; padding: 8px 0; border-top: 1px solid var(--line-soft); }
.rows > div[hidden] { display: none; }
.rows dt { color: var(--muted); font-size: 12.5px; flex: none; }
.rows dd { margin: 0; font-size: 13px; font-weight: 550; text-align: right; min-width: 0; }
.rows dd.val { display: flex; gap: 14px; justify-content: flex-end; }
.rows dd.val span { min-width: 62px; text-align: right; }

/* detail row */
.details { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 14px; }
@media (max-width: 819px) { .details { grid-template-columns: 1fr; } }
.details .card-head { padding-bottom: 4px; }

/* states */
.skel { color: transparent !important; background: linear-gradient(90deg, var(--line-soft), var(--line), var(--line-soft)); background-size: 200% 100%; border-radius: 6px; width: 68%; animation: shimmer 1.4s linear infinite; user-select: none; }
@keyframes shimmer { to { background-position: -200% 0; } }
body.stale .kpi .big, body.stale .kpi .base, body.stale .bar, body.stale .details .rows dd, body.stale .kpi .ico { opacity: .5; }
body.stale #chart { opacity: .72; }
@media (prefers-reduced-motion: reduce) {
  .skel { animation: none; }
  .bar > i { transition: none; }
}

/* phone */
@media (max-width: 639px) {
  .wrap { padding: 16px 12px 28px; }
  .top { margin-bottom: 14px; }
  .kpis { gap: 10px; margin-bottom: 10px; }
  .main, .details { gap: 10px; margin-bottom: 10px; }
  .kpi { padding: 12px 13px 12px; min-height: 112px; }
  .kpi .big { font-size: 24px; }
  .kpi .big .u { font-size: 13px; }
  .kpi .base { font-size: 12px; }
  .card-head { padding: 13px 13px 0; }
  .rows { padding: 4px 13px 10px; }
  .clear { margin: 10px 13px 6px; }
  .chart { padding: 8px 4px 6px 4px; }
  .details .card { padding-bottom: 2px; }
}
@media (min-width: 1440px) {
  .wrap { max-width: 1360px; }
}
</style>
</head>
<body>
<main class="wrap">
  <header class="top">
    <div>
      <h1 id="site">Aurora Power One</h1>
      <p class="sub" id="sub">Read-only inverter monitor</p>
    </div>
    <div class="topright">
      <a class="pill" href="/settings">Settings</a>
      <span class="pill" id="pill" data-tone="none"><i class="dot"></i><span id="pillText">Connecting…</span></span>
    </div>
  </header>

  <section class="problems" id="problems" hidden aria-live="polite"></section>

  <section class="kpis" id="kpis">
    <article class="card kpi">
      <div class="kpi-top">
        <span class="label">Power now</span>
        <span class="ico blue"><svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M8.8 1.8 3.8 8.6h3.7L7 14.2l5.2-6.9H8.5l.3-5.5Z"/></svg></span>
      </div>
      <div class="big skel" id="kPower">—</div>
      <div class="base" id="bPower">—</div>
    </article>
    <article class="card kpi">
      <div class="kpi-top">
        <span class="label">Energy today</span>
        <span class="ico green"><svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><circle cx="8" cy="8" r="2.8"/><path d="M8 1.6v1.7M8 12.7v1.7M1.6 8h1.7M12.7 8h1.7M3.5 3.5l1.2 1.2M11.3 11.3l1.2 1.2M12.5 3.5l-1.2 1.2M4.7 11.3l-1.2 1.2"/></svg></span>
      </div>
      <div class="big skel" id="kEnergy">—</div>
      <div class="base" id="bEnergy">—</div>
      <div class="bar" id="goalBar" role="progressbar" aria-label="Energy goal" aria-valuemin="0" aria-valuemax="100" hidden><i id="goalFill"></i></div>
    </article>
    <article class="card kpi">
      <div class="kpi-top">
        <span class="label">Grid</span>
        <span class="ico blue"><svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M5.5 2v3M10.5 2v3M3.5 5h9v1.8a4.5 4.5 0 0 1-9 0V5ZM8 11.3V14"/></svg></span>
      </div>
      <div class="big skel" id="kGrid">—</div>
      <div class="base" id="bGrid">—</div>
    </article>
    <article class="card kpi">
      <div class="kpi-top">
        <span class="label">Inverter</span>
        <span class="ico blue"><svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M7.2 9.4V3.1a1.6 1.6 0 0 1 3.2 0v6.3a3 3 0 1 1-3.2 0Z"/><path d="M8.8 6v4.8"/></svg></span>
      </div>
      <div class="big skel" id="kTemp">—</div>
      <div class="base" id="bTemp">—</div>
    </article>
  </section>

  <section class="main">
    <article class="card chart-card">
      <div class="card-head">
        <h2>Power</h2>
        <div class="seg" role="group" aria-label="Chart range">
          <button type="button" data-range="today" aria-pressed="true">Today</button>
          <button type="button" data-range="24h" aria-pressed="false">24 h</button>
        </div>
      </div>
      <div class="chart" id="chartWrap">
        <svg id="chart" role="img" aria-label="Power output"></svg>
        <div class="empty" id="chartEmpty">Connecting…</div>
        <div class="tip" id="tip" hidden></div>
      </div>
    </article>

    <article class="card status-card">
      <div class="card-head"><h2>Status</h2></div>
      <div class="clear" id="clearRow" hidden><i class="dot"></i><span>All clear</span></div>
      <dl class="rows">
        <div><dt>Global state</dt><dd id="rGlobal">—</dd></div>
        <div><dt>Inverter state</dt><dd id="rInverter">—</dd></div>
        <div><dt>DC/DC channel 1</dt><dd id="rDc1">—</dd></div>
        <div><dt>DC/DC channel 2</dt><dd id="rDc2">—</dd></div>
        <div><dt>Alarm</dt><dd id="rAlarm">—</dd></div>
        <div><dt>RS485 link</dt><dd id="rLink">—</dd></div>
      </dl>
    </article>
  </section>

  <section class="details">
    <article class="card">
      <div class="card-head"><h2>DC strings</h2></div>
      <dl class="rows">
        <div id="rowS1"><dt>String 1</dt><dd class="val"><span id="s1v">—</span><span id="s1i">—</span></dd></div>
        <div id="rowS2" hidden><dt>String 2</dt><dd class="val"><span id="s2v">—</span><span id="s2i">—</span></dd></div>
      </dl>
    </article>
    <article class="card">
      <div class="card-head"><h2>Energy</h2></div>
      <dl class="rows">
        <div><dt>This week</dt><dd id="eWeek">—</dd></div>
        <div><dt>This month</dt><dd id="eMonth">—</dd></div>
        <div><dt>This year</dt><dd id="eYear">—</dd></div>
        <div><dt>Lifetime</dt><dd id="eTotal">—</dd></div>
      </dl>
    </article>
    <article class="card">
      <div class="card-head"><h2>Device</h2></div>
      <dl class="rows">
        <div><dt>Model</dt><dd id="dModel">—</dd></div>
        <div><dt>P/N</dt><dd id="dPn">—</dd></div>
        <div><dt>Serial</dt><dd id="dSerial">—</dd></div>
        <div><dt>Firmware</dt><dd id="dFw">—</dd></div>
        <div><dt>RS485 address</dt><dd id="dAddr">—</dd></div>
        <div><dt>Gateway uptime</dt><dd id="dUp">—</dd></div>
      </dl>
    </article>
  </section>
</main>

<script>
(() => {
  'use strict';

  const $ = (id) => document.getElementById(id);
  const POLL_MS = 2000;
  const HIST_MS = 60000;
  const FAULT_GLOBAL = new Set([9, 10, 13, 15, 16, 17, 18, 19, 20, 21, 24, 26, 31, 32, 33, 35, 36]);
  const ALERT_SVG = '<svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M8 2.2 1.9 13h12.2L8 2.2Z"/><path d="M8 6.2v3.3M8 11.4h.01"/></svg>';

  const app = {
    snap: null,
    fetchOk: false,
    fetchTried: false,
    fetchedAt: 0,
    history: [],
    historyLoaded: false,
    range: 'today',
    wasOnline: false,
  };
  let stateTimer = null;
  let histTimer = null;
  let geom = null;

  const isNum = (v) => typeof v === 'number' && isFinite(v);

  // ---------- formatting ----------
  function setBig(el, parts) {
    el.textContent = '';
    el.append(document.createTextNode(parts.num));
    if (parts.unit) {
      const u = document.createElement('span');
      u.className = 'u';
      u.textContent = '\u00a0' + parts.unit;
      el.append(u);
    }
  }
  function powerParts(w) {
    if (!isNum(w)) return { num: '—', unit: '' };
    if (Math.abs(w) >= 1000) return { num: (w / 1000).toFixed(2), unit: 'kW' };
    return { num: String(Math.round(w)), unit: 'W' };
  }
  function powerText(w) {
    const p = powerParts(w);
    return p.unit ? p.num + ' ' + p.unit : p.num;
  }
  function energyParts(wh) {
    if (!isNum(wh)) return { num: '—', unit: '' };
    if (wh >= 1e6) return { num: (wh / 1e6).toFixed(2), unit: 'MWh' };
    if (wh >= 1000) return { num: (wh / 1000).toFixed(2), unit: 'kWh' };
    return { num: String(Math.round(wh)), unit: 'Wh' };
  }
  function energyText(wh) {
    const p = energyParts(wh);
    return p.unit ? p.num + ' ' + p.unit : p.num;
  }
  function goalText(wh) {
    if (!isNum(wh)) return '—';
    if (wh >= 1e6) return (wh / 1e6).toFixed(1) + ' MWh';
    if (wh >= 1000) return (wh / 1000).toFixed(1) + ' kWh';
    return Math.round(wh) + ' Wh';
  }
  function volts(v) { return isNum(v) ? v.toFixed(1) + ' V' : '—'; }
  function amps(a) { return isNum(a) ? a.toFixed(2) + ' A' : '—'; }
  function dur(s) {
    s = Math.max(0, Math.floor(s));
    if (s < 60) return s + ' s';
    if (s < 3600) return Math.floor(s / 60) + ' min';
    if (s < 86400) return Math.floor(s / 3600) + ' h';
    return Math.floor(s / 86400) + ' d ' + Math.floor((s % 86400) / 3600) + ' h';
  }
  function ago(s) {
    if (s < 60) return Math.max(1, Math.floor(s)) + ' s';
    return dur(s);
  }
  function localMidnight(epoch) {
    const d = new Date(epoch * 1000);
    d.setHours(0, 0, 0, 0);
    return Math.floor(d.getTime() / 1000);
  }
  function nowEpoch() {
    const s = app.snap;
    if (s && isNum(s.now) && s.now > 1700000000) return s.now;
    return Math.floor(Date.now() / 1000);
  }
  function hhmm(t, withDay) {
    const d = new Date(t * 1000);
    const hm = String(d.getHours()).padStart(2, '0') + ':' + String(d.getMinutes()).padStart(2, '0');
    if (!withDay) return hm;
    const days = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
    return days[d.getDay()] + ' ' + hm;
  }

  // ---------- freshness ----------
  function elapsedSinceFetch() {
    return app.fetchOk ? (performance.now() - app.fetchedAt) / 1000 : 0;
  }
  function effectiveAge() {
    if (!app.snap || app.snap.age == null) return null;
    return app.snap.age + elapsedSinceFetch();
  }
  function renderPill() {
    const pill = $('pill');
    let tone = 'none';
    let text = 'Connecting…';
    if (app.fetchTried && !app.fetchOk) {
      tone = 'bad';
      text = 'device unreachable';
    } else if (app.fetchOk && app.snap) {
      const s = app.snap;
      const age = effectiveAge();
      if (s.online) {
        tone = 'ok';
        text = age == null ? 'live' : 'updated ' + ago(age) + ' ago';
      } else if (s.age == null) {
        tone = 'warn';
        text = 'no inverter reply';
      } else {
        tone = 'warn';
        text = 'inverter offline · ' + ago(age == null ? s.age : age);
      }
    }
    pill.dataset.tone = tone;
    $('pillText').textContent = text;
  }

  // ---------- problems ----------
  function computeProblems() {
    const out = [];
    if (app.fetchTried && !app.fetchOk) {
      const since = app.fetchedAt ? (performance.now() - app.fetchedAt) / 1000 : null;
      out.push({
        level: 'bad',
        title: 'Dashboard device unreachable',
        detail: since != null ? 'last update ' + dur(since) + ' ago' : '',
        action: 'Check Wi-Fi and power',
      });
    }
    const s = app.snap;
    if (!s) return out;
    const m = s.m;
    const lim = s.limits;

    if (!s.online) {
      const age = effectiveAge();
      if (s.age == null) {
        out.push({
          level: 'bad',
          title: 'No reply from inverter yet',
          detail: '',
          action: 'Check RS485 A/B, termination and address ' + s.address,
        });
      } else {
        out.push({
          level: 'bad',
          title: 'No reply from inverter',
          detail: 'last reply ' + ago(age == null ? s.age : age) + ' ago',
          action: 'Check RS485 A/B, termination and address ' + s.address,
        });
      }
      return out;
    }

    const st = s.state;
    if (st.valid) {
      const fault = FAULT_GLOBAL.has(st.global);
      if (fault || st.alarm !== 0) {
        let title;
        let detail = '';
        if (fault) {
          title = 'Inverter fault · ' + st.globalName;
          if (st.alarm !== 0) detail = 'alarm: ' + st.alarmName;
        } else {
          title = 'Alarm · ' + st.alarmName;
        }
        out.push({ level: 'bad', title, detail, action: 'Check the inverter display' });
      }
    }
    if (isNum(m.temp) && m.temp > lim.tMax) {
      out.push({
        level: 'warn',
        title: 'Inverter temperature ' + Math.round(m.temp) + ' °C',
        detail: 'above ' + lim.tMax + ' °C',
        action: 'Check ventilation',
      });
    }
    const producing = isNum(m.power) && m.power > 50;
    if (producing && isNum(m.gridV) && (m.gridV < lim.vMin || m.gridV > lim.vMax)) {
      out.push({
        level: 'warn',
        title: 'Grid voltage ' + m.gridV.toFixed(1) + ' V',
        detail: m.gridV < lim.vMin ? 'below ' + lim.vMin + ' V' : 'above ' + lim.vMax + ' V',
        action: 'Check AC breaker and grid',
      });
    }
    if (producing && isNum(m.freq) && (m.freq < lim.fMin || m.freq > lim.fMax)) {
      out.push({
        level: 'warn',
        title: 'Grid frequency ' + m.freq.toFixed(2) + ' Hz',
        detail: m.freq < lim.fMin ? 'below ' + lim.fMin + ' Hz' : 'above ' + lim.fMax + ' Hz',
        action: 'Check AC breaker and grid',
      });
    }
    return out;
  }

  function renderProblems(list) {
    const box = $('problems');
    box.textContent = '';
    box.hidden = list.length === 0;
    for (const p of list) {
      const row = document.createElement('div');
      row.className = 'problem' + (p.level === 'bad' ? ' bad' : '');
      const icon = document.createElement('span');
      icon.className = 'picon';
      icon.innerHTML = ALERT_SVG;
      const main = document.createElement('div');
      main.className = 'pmain';
      const title = document.createElement('span');
      title.className = 'ptitle';
      title.textContent = p.title;
      main.append(title);
      if (p.detail) {
        const d = document.createElement('span');
        d.className = 'pdetail';
        d.textContent = p.detail;
        main.append(d);
      }
      const act = document.createElement('span');
      act.className = 'pact';
      act.textContent = p.action;
      row.append(icon, main, act);
      box.append(row);
    }
  }

  // ---------- KPIs ----------
  function todayPeak() {
    const s = app.snap;
    const now = nowEpoch();
    const t0 = localMidnight(now);
    let peak = null;
    for (const p of app.history) {
      if (p[0] >= t0 && p[0] <= now + 60 && isNum(p[1])) peak = peak == null ? p[1] : Math.max(peak, p[1]);
    }
    if (s && s.online && isNum(s.m.power)) peak = peak == null ? s.m.power : Math.max(peak, s.m.power);
    return peak;
  }

  function renderKpis() {
    const s = app.snap;
    if (!s) return;
    const m = s.m;
    const e = s.e;
    const lim = s.limits;
    const online = !!s.online;

    // power
    setBig($('kPower'), powerParts(m.power));
    const peak = todayPeak();
    $('bPower').textContent = peak == null ? 'peak today —' : 'peak today ' + powerText(peak);

    // energy today vs goal
    const day = e.day;
    setBig($('kEnergy'), energyParts(day));
    const goal = lim.goalWh;
    const base = $('bEnergy');
    const bar = $('goalBar');
    if (goal > 0) {
      bar.hidden = false;
      const pct = isNum(day) ? Math.max(0, Math.min(100, (day / goal) * 100)) : 0;
      $('goalFill').style.width = pct.toFixed(1) + '%';
      bar.setAttribute('aria-valuenow', String(Math.round(pct)));
      if (!isNum(day)) {
        base.textContent = 'goal ' + goalText(goal);
      } else {
        // Round the day value the same way it is shown on the tile, so value + left = goal.
        const dayShown = Math.round(day / 10) * 10;
        if (dayShown >= goal) base.textContent = 'goal reached · ' + goalText(goal);
        else base.textContent = energyText(goal - dayShown) + ' left · goal ' + goalText(goal);
      }
    } else {
      bar.hidden = true;
      base.textContent = 'no goal set';
    }

    // grid
    const gv = m.gridV;
    const fr = m.freq;
    setBig($('kGrid'), { num: isNum(gv) ? gv.toFixed(1) : '—', unit: isNum(gv) ? 'V' : '' });
    const bGrid = $('bGrid');
    bGrid.classList.remove('warn-text');
    const parts = [];
    if (isNum(fr)) parts.push(fr.toFixed(2) + ' Hz');
    if (online && isNum(m.power) && isNum(gv)) {
      if (m.power > 50) {
        if (gv < lim.vMin) { parts.push('voltage low'); bGrid.classList.add('warn-text'); }
        else if (gv > lim.vMax) { parts.push('voltage high'); bGrid.classList.add('warn-text'); }
        else if (isNum(fr) && (fr < lim.fMin || fr > lim.fMax)) { parts.push('frequency out'); bGrid.classList.add('warn-text'); }
        else parts.push('in range');
      } else {
        parts.push('standby');
      }
    }
    bGrid.textContent = parts.length ? parts.join(' · ') : '—';

    // inverter temperature + state
    const tp = m.temp;
    setBig($('kTemp'), { num: isNum(tp) ? String(Math.round(tp)) : '—', unit: isNum(tp) ? '°C' : '' });
    const bTemp = $('bTemp');
    bTemp.classList.toggle('warn-text', !!(isNum(tp) && tp > lim.tMax));
    bTemp.textContent = s.state.valid ? s.state.globalName : '—';
  }

  // ---------- status & details ----------
  function setRow(id, text, warn) {
    const el = $(id);
    el.textContent = text;
    el.classList.toggle('warn-text', !!warn);
  }

  function renderStatus(problemCount) {
    const s = app.snap;
    const st = s && s.state;
    const valid = !!(st && st.valid);
    setRow('rGlobal', valid ? st.globalName : '—', valid && FAULT_GLOBAL.has(st.global));
    setRow('rInverter', valid ? st.inverterName : '—', false);
    setRow('rDc1', valid ? st.dc1Name : '—', false);
    setRow('rDc2', valid ? st.dc2Name : '—', false);
    setRow('rAlarm', valid ? st.alarmName : '—', valid && st.alarm !== 0);
    if (s && (s.link.ok || s.link.err)) {
      $('rLink').textContent = s.link.ok + ' ok · ' + s.link.err + ' err';
    } else {
      $('rLink').textContent = '—';
    }
    $('clearRow').hidden = problemCount > 0 || !s;
  }

  function renderDetails() {
    const s = app.snap;
    const m = s ? s.m : null;
    const e = s ? s.e : null;
    const d = s ? s.device : null;

    const v1 = m && isNum(m.inV1) ? m.inV1 : null;
    const i1 = m && isNum(m.inI1) ? m.inI1 : null;
    const v2 = m && isNum(m.inV2) ? m.inV2 : null;
    const i2 = m && isNum(m.inI2) ? m.inI2 : null;
    $('s1v').textContent = volts(v1);
    $('s1i').textContent = amps(i1);
    const has2 = v2 != null || i2 != null;
    $('rowS2').hidden = !has2;
    $('s2v').textContent = volts(v2);
    $('s2i').textContent = amps(i2);

    $('eWeek').textContent = e ? energyText(e.week) : '—';
    $('eMonth').textContent = e ? energyText(e.month) : '—';
    $('eYear').textContent = e ? energyText(e.year) : '—';
    $('eTotal').textContent = e ? energyText(e.total) : '—';

    $('dModel').textContent = d ? (d.model || (d.version ? 'Aurora ' + d.version : '—')) : '—';
    $('dPn').textContent = d && d.pn ? d.pn : '—';
    $('dSerial').textContent = d && d.serial ? d.serial : '—';
    $('dFw').textContent = d && d.fw ? d.fw : '—';
    $('dAddr').textContent = s ? String(s.address) : '—';
    $('dUp').textContent = s ? dur(s.uptime) : '—';
  }

  function renderHeader() {
    const s = app.snap;
    const d = s && s.device;
    const site = (s && s.site) || 'Aurora Power One';
    $('site').textContent = site;
    document.title = site;
    const bits = [];
    if (d) {
      if (d.model) bits.push(d.model);
      if (d.serial) bits.push('SN ' + d.serial);
    }
    $('sub').textContent = bits.length ? bits.join(' · ') : 'Read-only inverter monitor';
  }

  // ---------- chart ----------
  function buildSeries() {
    const s = app.snap;
    const now = nowEpoch();
    const interval = (s && s.history && s.history.interval) || 60;
    const t0mid = localMidnight(now);
    let t0, t1;
    if (app.range === 'today') {
      t0 = t0mid;
      t1 = t0mid + 86400;
    } else {
      t0 = now - 86400;
      t1 = now;
    }
    const pts = [];
    for (const p of app.history) {
      if (p[0] >= t0 && p[0] <= t1 && isNum(p[1])) pts.push([p[0], p[1]]);
    }
    if (s && s.online && isNum(s.m.power) && isNum(s.now) && s.now > 1700000000) {
      const liveT = s.now;
      if (liveT >= t0 && liveT <= t1) {
        if (pts.length) {
          const last = pts[pts.length - 1];
          if (Math.floor(last[0] / 60) === Math.floor(liveT / 60)) pts[pts.length - 1] = [liveT, s.m.power];
          else if (liveT > last[0]) pts.push([liveT, s.m.power]);
        } else {
          pts.push([liveT, s.m.power]);
        }
      }
    }
    return { pts, t0, t1, interval, now };
  }

  function niceStep(raw) {
    if (!(raw > 0)) return 100;
    const mag = Math.pow(10, Math.floor(Math.log10(raw)));
    const norm = raw / mag;
    let step;
    if (norm <= 1) step = 1;
    else if (norm <= 2) step = 2;
    else if (norm <= 2.5) step = 2.5;
    else if (norm <= 5) step = 5;
    else step = 10;
    return step * mag;
  }
  function axisNum(v) {
    if (v >= 1000) {
      const k = v / 1000;
      return (Number.isInteger(k) ? String(k) : k.toFixed(1)) + 'k';
    }
    return String(Math.round(v));
  }

  function renderChart() {
    const svg = $('chart');
    const wrap = $('chartWrap');
    const W = Math.max(240, Math.round(svg.clientWidth || wrap.clientWidth || 640));
    const H = Math.max(170, Math.round(svg.clientHeight || 240));
    svg.setAttribute('viewBox', '0 0 ' + W + ' ' + H);
    const s = app.snap;
    const series = buildSeries();
    const pts = series.pts, t0 = series.t0, t1 = series.t1, interval = series.interval, now = series.now;
    const padL = 38, padR = 10, padT = 10, padB = 26;
    const iw = W - padL - padR, ih = H - padT - padB;

    let maxW = 0;
    for (const p of pts) if (p[1] > maxW) maxW = p[1];
    let step, yMax;
    if (maxW <= 0) { step = 250; yMax = 1000; }
    else { step = niceStep((maxW * 1.08) / 3); yMax = step * 3; }

    const x = (t) => padL + ((t - t0) / (t1 - t0)) * iw;
    const y = (w) => padT + ih - (Math.max(0, Math.min(yMax, w)) / yMax) * ih;
    const baseY = padT + ih;

    let out = '';
    for (let i = 0; i <= 3; i++) {
      const v = step * i;
      const yy = y(v).toFixed(1);
      out += '<line class="grid-line" x1="' + padL + '" x2="' + (W - padR) + '" y1="' + yy + '" y2="' + yy + '"/>';
      out += '<text class="axis-text" x="' + (padL - 7) + '" y="' + (y(v) + 3.5).toFixed(1) + '" text-anchor="end">' + axisNum(v) + '</text>';
    }
    const labels = ['00:00', '06:00', '12:00', '18:00', '24:00'];
    for (let i = 0; i < 5; i++) {
      const tt = t0 + (86400 * i) / 4;
      const xx = x(tt).toFixed(1);
      const anchor = i === 0 ? 'start' : i === 4 ? 'end' : 'middle';
      const label = app.range === 'today' ? labels[i] : hhmm(tt, false);
      out += '<text class="axis-text" x="' + xx + '" y="' + (H - 6) + '" text-anchor="' + anchor + '">' + label + '</text>';
    }

    // split the series at gaps
    const segs = [];
    let seg = [];
    let prevT = null;
    for (const p of pts) {
      if (prevT != null && p[0] - prevT > interval * 2.5 && seg.length) { segs.push(seg); seg = []; }
      seg.push(p);
      prevT = p[0];
    }
    if (seg.length) segs.push(seg);

    let lineD = '', areaD = '';
    for (const sg of segs) {
      if (sg.length < 2) continue;
      let d = '';
      for (let i = 0; i < sg.length; i++) {
        d += (i === 0 ? 'M' : 'L') + x(sg[i][0]).toFixed(1) + ' ' + y(sg[i][1]).toFixed(1);
      }
      lineD += d;
      areaD += d + 'L' + x(sg[sg.length - 1][0]).toFixed(1) + ' ' + baseY + 'L' + x(sg[0][0]).toFixed(1) + ' ' + baseY + 'Z';
    }
    if (areaD) out += '<path class="series-area" d="' + areaD + '"/>';
    if (lineD) out += '<path class="series-line" d="' + lineD + '"/>';
    for (const sg of segs) {
      if (sg.length === 1) {
        out += '<circle class="now-dot" cx="' + x(sg[0][0]).toFixed(1) + '" cy="' + y(sg[0][1]).toFixed(1) + '" r="3.5"/>';
      }
    }

    if (pts.length) {
      const last = pts[pts.length - 1];
      if (app.range === 'today' && now >= t0 && now <= t1) {
        const nx = x(now).toFixed(1);
        out += '<line class="now-line" x1="' + nx + '" x2="' + nx + '" y1="' + padT + '" y2="' + baseY + '"/>';
      }
      if (!(segs.length === 1 && segs[0].length === 1)) {
        out += '<circle class="now-dot" cx="' + x(last[0]).toFixed(1) + '" cy="' + y(last[1]).toFixed(1) + '" r="4"/>';
      }
    }
    out += '<g id="hoverG" style="display:none"><line class="hover-line" x1="0" x2="0" y1="' + padT + '" y2="' + baseY + '"/><circle class="hover-dot" cx="0" cy="0" r="4.5"/></g>';
    svg.innerHTML = out;
    svg.setAttribute('aria-label', 'Power output, ' + (app.range === 'today' ? 'today' : 'last 24 hours') +
      (pts.length ? ', latest ' + powerText(pts[pts.length - 1][1]) : ', no samples'));

    geom = { W, H, padL, padR, padT, padB, baseY, t0, t1, x, y, pts };

    const empty = $('chartEmpty');
    if (!pts.length) {
      let msg;
      if (app.fetchTried && !app.fetchOk) msg = 'Dashboard device unreachable';
      else if (!s) msg = 'Connecting…';
      else if (!s.online) msg = s.age == null ? 'No inverter data yet' : 'Inverter offline — no recent samples';
      else msg = 'Waiting for first sample';
      empty.textContent = msg;
      empty.hidden = false;
    } else {
      empty.hidden = true;
    }
  }

  function hideTip() {
    const tip = $('tip');
    if (tip) tip.hidden = true;
    const hoverG = document.querySelector('#chart #hoverG');
    if (hoverG) hoverG.style.display = 'none';
  }

  function onPointer(e) {
    if (!geom || !geom.pts.length) return;
    const svg = $('chart');
    const rect = svg.getBoundingClientRect();
    if (!rect.width) return;
    const px = ((e.clientX - rect.left) / rect.width) * geom.W;
    if (px < geom.padL - 10 || px > geom.W - geom.padR + 10) { hideTip(); return; }
    const t = geom.t0 + ((px - geom.padL) / (geom.W - geom.padL - geom.padR)) * (geom.t1 - geom.t0);
    let best = 0, bestD = Infinity;
    for (let i = 0; i < geom.pts.length; i++) {
      const d = Math.abs(geom.pts[i][0] - t);
      if (d < bestD) { bestD = d; best = i; }
    }
    const p = geom.pts[best];
    const gx = geom.x(p[0]);
    const gy = geom.y(p[1]);
    const hoverG = svg.querySelector('#hoverG');
    if (hoverG) {
      hoverG.style.display = '';
      const line = hoverG.querySelector('line');
      const dot = hoverG.querySelector('circle');
      line.setAttribute('x1', gx.toFixed(1));
      line.setAttribute('x2', gx.toFixed(1));
      dot.setAttribute('cx', gx.toFixed(1));
      dot.setAttribute('cy', gy.toFixed(1));
    }
    const tip = $('tip');
    tip.hidden = false;
    tip.textContent = '';
    const tv = document.createElement('div');
    tv.className = 'tv';
    tv.textContent = powerText(p[1]);
    const tt = document.createElement('div');
    tt.className = 'tt';
    tt.textContent = app.range === '24h' ? hhmm(p[0], true) : hhmm(p[0], false);
    tip.append(tv, tt);
    // SVG elements have no offsetLeft/offsetTop: position relative to the chart card's padding box.
    const wrap = $('chartWrap');
    const wr = wrap.getBoundingClientRect();
    const svgLeft = rect.left - (wr.left + wrap.clientLeft);
    const svgTop = rect.top - (wr.top + wrap.clientTop);
    const left = svgLeft + Math.max(58, Math.min(geom.W - 58, gx));
    const top = Math.max(50, svgTop + gy - 10);
    tip.style.left = left + 'px';
    tip.style.top = top + 'px';
  }

  // ---------- render ----------
  function render() {
    if (app.snap || app.fetchTried) {
      document.querySelectorAll('.skel').forEach((el) => el.classList.remove('skel'));
    }
    const stale = !!((app.snap && !app.snap.online) || (app.fetchTried && !app.fetchOk));
    document.body.classList.toggle('stale', stale);
    renderHeader();
    renderPill();
    const problems = computeProblems();
    renderProblems(problems);
    renderKpis();
    renderStatus(problems.length);
    renderDetails();
    renderChart();
    document.querySelectorAll('.seg button').forEach((b) => {
      b.setAttribute('aria-pressed', String(b.dataset.range === app.range));
    });
  }

  // ---------- network ----------
  async function fetchState() {
    try {
      const res = await fetch('/api/state', { cache: 'no-store', signal: AbortSignal.timeout(8000) });
      if (!res.ok) throw new Error('http ' + res.status);
      const data = await res.json();
      const wasOnline = app.wasOnline;
      app.snap = data;
      app.wasOnline = !!data.online;
      app.fetchOk = true;
      app.fetchTried = true;
      app.fetchedAt = performance.now();
      render();
      if (data.online && !wasOnline) fetchHistory();
    } catch (err) {
      app.fetchTried = true;
      app.fetchOk = false;
      render();
    } finally {
      clearTimeout(stateTimer);
      stateTimer = setTimeout(fetchState, POLL_MS);
    }
  }

  async function fetchHistory() {
    try {
      const res = await fetch('/api/history', { cache: 'no-store', signal: AbortSignal.timeout(8000) });
      if (!res.ok) throw new Error('http ' + res.status);
      const data = await res.json();
      if (Array.isArray(data.points)) app.history = data.points;
      app.historyLoaded = true;
      renderKpis();  // today's peak depends on history
      renderChart();
    } catch (err) {
      app.historyLoaded = false;
    } finally {
      clearTimeout(histTimer);
      histTimer = setTimeout(fetchHistory, app.historyLoaded ? HIST_MS : 5000);
    }
  }

  // ---------- boot ----------
  const svg = $('chart');
  svg.addEventListener('pointermove', onPointer);
  svg.addEventListener('pointerdown', onPointer);
  svg.addEventListener('pointerleave', hideTip);

  document.querySelectorAll('.seg button').forEach((btn) => {
    btn.addEventListener('click', () => {
      if (app.range === btn.dataset.range) return;
      app.range = btn.dataset.range;
      hideTip();
      renderChart();
      document.querySelectorAll('.seg button').forEach((b) => {
        b.setAttribute('aria-pressed', String(b.dataset.range === app.range));
      });
    });
  });

  if (typeof ResizeObserver !== 'undefined') {
    new ResizeObserver(() => renderChart()).observe($('chartWrap'));
  } else {
    window.addEventListener('resize', () => renderChart());
  }

  render();
  fetchState();
  fetchHistory();
  setInterval(renderPill, 1000);
})();
</script>
</body>
</html>
)POWERONE_HTML";
