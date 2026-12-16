#pragma once
/*
 * 10_SG_OTA.h - SUN DIAG GAUGE CYD V2 (ESP32-2432S028 / 320x240 / LVGL 8.3)
 *   Wi-Fi AP web OTA (POST /update via Update.h) + read-only AF LOG portal.
 *
 * DESIGN RULES (safety / non-blocking)
 *  - Entering OTA mode FIRST stops/disconnects the BLE client (sgBleDisconnect)
 *    so the 2.4 GHz radio + heap belong to the Wi-Fi AP. BLE scan/connect is
 *    stopped too; sgBleTask() is not called while OTA mode is active.
 *  - The LVGL status screen is built once and only painted from loop() by
 *    sgOtaTask(); the WebServer is polled with handleClient() (non-blocking),
 *    never a blocking HTTP call. Nothing in this file delays LVGL drawing
 *    except the final 350 ms delay before esp_restart().
 *  - AF LOG data is read-only here: this file never clears/creates matrix
 *    samples, never touches NVS, DTC or SmartHealth. It only exposes getters
 *    from 07F_SG_Page6_AfLog_V2.h and renders them to CSV/JSON/HTML.
 *  - Existing Page 4 controls, DTC read/clear (engine-running lock), NVS keys
 *    and BLE safety gates are untouched. OTA is the only new action.
 *
 * WEB ENDPOINTS (http://192.168.4.1)
 *   GET  /              dark portal: version, .bin upload + XHR progress,
 *                       12x8 matrix preview (AFR/IGN/INJ tabs), CSV download
 *   POST /update        stream .bin through Update.h, live progress, reboot
 *   GET  /aflog.csv     text/csv attachment sun_diag_aflog.csv (12x8 x 3 modes)
 *   GET  /aflog.json    same matrix as JSON (used by the HTML preview)
 *   POST /reboot        restart the display
 *
 * AP: SDG-CYD-OTA / 12345678   (192.168.4.1, port 80)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <lvgl.h>

#include "00_SG_Config.h"
#include "09_SG_Input.h"             // button state + sgBle/ssd helpers, sgOtaEnterMode decl
#include "02_SG_BleClient.h"         // sgBleDisconnect(), sgBleIsConnected()
#include "07_SG_UI_V2_ALL.h"         // sgThemeV3 / LVGL helpers used by Page 4
#include "07F_SG_Page6_AfLog_V2.h"   // read-only matrix getters
#include "15_SG_Watchdog.h"          // sgWatchdogReset() during OTA/upload

// ==============================================================================
// CONFIG
// ==============================================================================
static const char *const OTA_SSID = "SDG-CYD-OTA";
static const char *const OTA_PASS = "12345678";
static const uint16_t OTA_PORT = 80;
static const uint32_t OTA_EXIT_HOLD_MS = 800UL;    // IO35 0.8 s = exit/reboot
static const uint32_t OTA_PAINT_MS = 100UL;         // LVGL progress paint throttle
static const uint32_t OTA_REBOOT_DELAY_MS = 350UL;  // let the HTTP response flush

// ==============================================================================
// STATE
// ==============================================================================
static WebServer *otaServer = nullptr;

static bool     otaActive = false;        // AP + server + LVGL screen live
static bool     otaServerUp = false;
static bool     otaExitRequested = false;
static bool     otaCommitPending = false; // Update.end(true) done, reboot next tick
static bool     otaRebootPending = false; // restart on next sgOtaTask()
static bool     otaFail = false;
static char     otaError[48] = {0};

static volatile uint32_t otaProgressPct = 0;   // written by upload hook, painted here
static uint32_t otaLastPaintMs = 0;
static bool     otaBtnPrevHeld = false;
static uint32_t otaBtnDownMs = 0;

// LVGL widgets (created once on entry, deleted on exit)
static lv_obj_t *otaRoot = nullptr;
static lv_obj_t *otaBar = nullptr;
static lv_obj_t *otaPctLabel = nullptr;
static lv_obj_t *otaStatusLabel = nullptr;

// ==============================================================================
// LOCAL PALETTE (matches the V3 dark-carbon look; independent of sgThemeV3)
// ==============================================================================
static const lv_color_t OTA_BG     = lv_color_hex(0x0B0F14);
static const lv_color_t OTA_CARD   = lv_color_hex(0x151B22);
static const lv_color_t OTA_LINE   = lv_color_hex(0x2A3440);
static const lv_color_t OTA_TEXT   = lv_color_hex(0xE6EDF3);
static const lv_color_t OTA_DIM    = lv_color_hex(0x8B98A5);
static const lv_color_t OTA_CYAN   = lv_color_hex(0x38D9FF);
static const lv_color_t OTA_AMBER  = lv_color_hex(0xFFB020);
static const lv_color_t OTA_RED    = lv_color_hex(0xFF5C5C);
static const lv_color_t OTA_GREEN  = lv_color_hex(0x3DDC84);

// ==============================================================================
// SMALL HELPERS
// ==============================================================================
static void otaResetUiPointers() {
  otaRoot = nullptr;
  otaBar = nullptr;
  otaPctLabel = nullptr;
  otaStatusLabel = nullptr;
}

// Drop button edges/flags queued while OTA mode was active so a stale
// press/release cannot fire a page action after the exit/reboot.
static void otaResetButtonState() {
  sgBtnEdgeHead = 0;
  sgBtnEdgeTail = 0;
  sgBtnPressed = false;
  sgBtnLongFired = false;
  sgButtonIsHeld = false;
  sgButtonPressStartMs = 0;
  sgBtnDownMs = 0;
  sgBtnActionLocked = false;
  sgButtonStuckFault = false;
  sgBtnBurstActions = 0;
  sgBtnBurstWindowMs = 0;
}

static void otaSetStatus(const char *text, lv_color_t color) {
  if (!otaStatusLabel) return;
  lv_label_set_text(otaStatusLabel, text);
  lv_obj_set_style_text_color(otaStatusLabel, color, LV_PART_MAIN);
}

static void otaPaintProgress(uint32_t pct) {
  if (!otaBar) return;
  if (pct > 100U) pct = 100U;
  lv_bar_set_value(otaBar, (int32_t)pct, LV_ANIM_OFF);
  if (otaPctLabel) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%u%%", (unsigned)pct);
    lv_label_set_text(otaPctLabel, buf);
  }
}

static lv_obj_t *otaMakeLabel(lv_obj_t *parent, const char *text, int x, int y, int w,
                             lv_color_t color, const lv_font_t *font,
                             lv_text_align_t align = LV_TEXT_ALIGN_LEFT) {
  lv_obj_t *o = lv_label_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_width(o, w);
  lv_label_set_text(o, text ? text : "");
  lv_obj_set_style_text_color(o, color, LV_PART_MAIN);
  lv_obj_set_style_text_font(o, font, LV_PART_MAIN);
  lv_obj_set_style_text_align(o, align, LV_PART_MAIN);
  lv_label_set_long_mode(o, LV_LABEL_LONG_CLIP);
  return o;
}

static lv_obj_t *otaMakeCard(lv_obj_t *parent, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, OTA_CARD, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(o, OTA_LINE, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 4, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  return o;
}

// ==============================================================================
// LVGL OTA STATUS SCREEN (built once; painted by sgOtaTask only)
// ==============================================================================
static void otaBuildScreen() {
  if (otaRoot) return;

  // Layer top: survives sgLvBuildPage() (which calls lv_obj_clean(screen)) and
  // stays above the active page. Deleted explicitly on exit.
  lv_obj_t *parent = lv_layer_top();

  otaRoot = lv_obj_create(parent);
  lv_obj_set_size(otaRoot, 320, 240);
  lv_obj_clear_flag(otaRoot, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(otaRoot, OTA_BG, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(otaRoot, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(otaRoot, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(otaRoot, 0, LV_PART_MAIN);

  // Header
  lv_obj_t *hd = otaMakeCard(otaRoot, 0, 0, 320, 30);
  lv_obj_set_style_bg_color(hd, lv_color_hex(0x111820), LV_PART_MAIN);
  otaMakeLabel(hd, "OTA / AF LOG PORTAL", 10, 7, 300, OTA_CYAN, &lv_font_montserrat_14);

  otaMakeLabel(otaRoot, "AP: SDG-CYD-OTA | 192.168.4.1", 10, 34, 300, OTA_TEXT,
               &lv_font_montserrat_12);

  // Access card
  lv_obj_t *card = otaMakeCard(otaRoot, 10, 52, 300, 70);
  otaMakeLabel(card, "SSID   SDG-CYD-OTA", 12, 6, 276, OTA_TEXT, &lv_font_montserrat_12);
  otaMakeLabel(card, "PASS   12345678", 12, 24, 276, OTA_AMBER, &lv_font_montserrat_12);
  otaMakeLabel(card, "URL    http://192.168.4.1", 12, 42, 276, OTA_GREEN,
               &lv_font_montserrat_12);

  // Progress
  otaMakeLabel(otaRoot, "UPLOAD PROGRESS", 10, 128, 200, OTA_DIM, &lv_font_montserrat_10);
  otaPctLabel = otaMakeLabel(otaRoot, "0%", 240, 126, 70, OTA_CYAN, &lv_font_montserrat_12,
                             LV_TEXT_ALIGN_RIGHT);

  otaBar = lv_bar_create(otaRoot);
  lv_obj_set_pos(otaBar, 10, 144);
  lv_obj_set_size(otaBar, 300, 14);
  lv_bar_set_range(otaBar, 0, 100);
  lv_obj_set_style_radius(otaBar, 2, LV_PART_MAIN);
  lv_obj_set_style_radius(otaBar, 2, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(otaBar, lv_color_hex(0x1B222B), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(otaBar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(otaBar, OTA_CYAN, LV_PART_INDICATOR);

  otaStatusLabel = otaMakeLabel(otaRoot, "READY - WAITING FOR .BIN UPLOAD", 10, 166, 300,
                               OTA_AMBER, &lv_font_montserrat_12, LV_TEXT_ALIGN_CENTER);

  otaMakeLabel(otaRoot, "BLE OFF | WIFI AP ONLY | DO NOT POWER OFF", 10, 190, 300,
               OTA_DIM, &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);

  // Exit / reboot button
  lv_obj_t *btn = lv_btn_create(otaRoot);
  lv_obj_set_pos(btn, 80, 206);
  lv_obj_set_size(btn, 160, 28);
  lv_obj_set_style_bg_color(btn, OTA_CARD, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(btn, OTA_CYAN, LV_PART_MAIN);
  lv_obj_set_style_radius(btn, 4, LV_PART_MAIN);
  lv_obj_set_style_pad_all(btn, 0, LV_PART_MAIN);
  lv_obj_t *bl = lv_label_create(btn);
  lv_label_set_text(bl, "EXIT / REBOOT");
  lv_obj_set_style_text_font(bl, &lv_font_montserrat_12, LV_PART_MAIN);
  lv_obj_set_style_text_color(bl, OTA_CYAN, LV_PART_MAIN);
  lv_obj_center(bl);
  lv_obj_add_event_cb(btn, [](lv_event_t *) {
    if (otaActive) otaExitRequested = true;
  }, LV_EVENT_CLICKED, nullptr);
}

// ==============================================================================
// AF LOG EXPORT (read-only)
// ==============================================================================
static void handleAfLogJson() {
  String js;
  js.reserve(6144);
  js += "{\"fw\":\"";
  js += SG_FIRMWARE_VERSION;
  js += "\",\"build\":\"";
  js += SG_BUILD_LABEL;
  js += "\",\"rows\":12,\"cols\":8,\"modes\":[";

  static const char *const names[3] = {"AFR", "IGN", "INJ"};
  static const uint16_t bins[12] = {1000, 1500, 2000, 2500, 3000, 4000,
                                    5000, 6000, 7000, 8000, 9000, 10000};

  for (uint8_t m = 0; m < 3; ++m) {
    if (m) js += ',';
    js += "{\"name\":\"";
    js += names[m];
    js += "\",\"active\":";
    js += String((unsigned)sgPage6V2::afModeActiveCells(m));
    js += ",\"samples\":";
    js += String((unsigned long)sgPage6V2::afModeSampleCount(m));
    js += ",\"bins\":[";
    for (uint8_t r = 0; r < 12; ++r) {
      if (r) js += ',';
      js += String(bins[r]);
    }
    js += "],\"cells\":[";
    char cell[28];
    for (uint8_t r = 0; r < 12; ++r) {
      for (uint8_t c = 0; c < 8; ++c) {
        if (r || c) js += ',';
        const uint16_t n = sgPage6V2::afCellCount(r, c, m);
        js += '[';
        if (n == 0U) {
          js += "null,null";
        } else {
          snprintf(cell, sizeof(cell), "%.2f,%u", sgPage6V2::afCellAverage(r, c, m),
                   (unsigned)n);
          js += cell;
        }
        js += ']';
      }
    }
    js += "]}";
  }
  js += "]}";
  otaServer->send(200, "application/json", js);
}

static void handleAfLogCsv() {
  String csv;
  csv.reserve(8192);
  csv += "SUN DIAG AF LOG\r\n";
  csv += "firmware,";
  csv += SG_FIRMWARE_VERSION;
  csv += "\r\n";
  csv += "build,";
  csv += SG_BUILD_LABEL;
  csv += "\r\n";
  csv += "rows,12 (RPM 1000..10000+)\r\n";
  csv += "cols,8 (TPS 0,5,10,20,35,50,75,100)\r\n";
  csv += "samples_total,";
  csv += String((unsigned long)sgPage6V2::afMatrixSampleCount());
  csv += "\r\n\r\n";

  static const char *const names[3] = {"AFR", "IGN", "INJ"};
  static const char *const tps[8] = {"0", "5", "10", "20", "35", "50", "75", "100"};
  static const uint16_t bins[12] = {1000, 1500, 2000, 2500, 3000, 4000,
                                    5000, 6000, 7000, 8000, 9000, 10000};

  for (uint8_t m = 0; m < 3; ++m) {
    csv += "# ";
    csv += names[m];
    csv += "\r\nRPM,";
    for (uint8_t c = 0; c < 8; ++c) {
      if (c) csv += ',';
      csv += "TPS_";
      csv += tps[c];
    }
    csv += "\r\n";

    for (uint8_t r = 0; r < 12; ++r) {
      csv += String(bins[r]);
      csv += ',';
      for (uint8_t c = 0; c < 8; ++c) {
        if (c) csv += ',';
        const uint16_t n = sgPage6V2::afCellCount(r, c, m);
        if (n == 0U) {
          csv += "--";
        } else {
          char v[24];
          snprintf(v, sizeof(v), "%.2f", sgPage6V2::afCellAverage(r, c, m));
          csv += v;
        }
      }
      csv += "\r\n";
    }
    csv += "\r\n";
  }

  otaServer->sendHeader("Content-Disposition",
                       "attachment; filename=\"sun_diag_aflog.csv\"");
  otaServer->send(200, "text/csv", csv);
}

// ==============================================================================
// WEB: PORTAL + OTA UPLOAD + REBOOT
// ==============================================================================
static const char PAGE_HTML[] = R"HTML(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SDG-CYD OTA / AF LOG</title>
<style>
:root{--bg:#0b0f14;--card:#151b22;--line:#2a3440;--txt:#e6edf3;--dim:#8b98a5;--cyan:#38d9ff;--amber:#ffb020;--red:#ff5c5c}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--txt);font:14px/1.4 system-ui,Segoe UI,Roboto,sans-serif;padding:14px}
h1{font-size:20px;margin:0 0 4px;color:var(--cyan)}
h2{font-size:15px;margin:0 0 10px}
.sub{color:var(--dim);font-size:12px;margin:4px 0 10px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:12px;margin:10px 0}
label{display:block;font-size:12px;color:var(--dim);margin:8px 0 4px}
input[type=file]{width:100%;padding:8px;background:#0e141a;border:1px solid var(--line);border-radius:8px;color:var(--txt)}
button{background:#1d2731;color:var(--txt);border:1px solid var(--line);border-radius:8px;padding:10px 12px;font-size:14px;cursor:pointer;margin:4px 4px 0 0}
button:hover{border-color:var(--cyan)}
button.primary{background:var(--cyan);color:#04121a;font-weight:600;border-color:var(--cyan)}
button.danger{border-color:var(--red);color:var(--red)}
progress{width:100%;height:18px;appearance:none;border:none;border-radius:9px;overflow:hidden;background:#0e141a}
progress::-webkit-progress-bar{background:#0e141a;border-radius:9px}
progress::-webkit-progress-value{background:var(--cyan);border-radius:9px}
progress::-moz-progress-bar{background:var(--cyan);border-radius:9px}
#stat{margin-top:8px;font-size:13px;color:var(--dim);min-height:18px}
.tabs{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:8px}
.tabs button{margin:0;padding:6px 10px;font-size:13px}
.tabs button.on{border-color:var(--cyan);color:var(--cyan)}
.tablewrap{max-height:260px;overflow:auto;border:1px solid var(--line);border-radius:8px}
table{border-collapse:collapse;width:100%;font-size:12px;font-variant-numeric:tabular-nums}
th,td{padding:5px 7px;text-align:right;border-bottom:1px solid #1d252d;white-space:nowrap}
th:first-child,td:first-child{text-align:left}
th{background:#1b232c;color:var(--dim);position:sticky;top:0;z-index:1}
td.empty{color:#5b6773}
.meta{color:var(--dim);font-size:12px;margin-top:8px}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
a.button{display:inline-block}
</style></head><body>
<h1>SDG-CYD OTA</h1>
<div class="sub" id="fw">firmware - loading...</div>

<div class="card">
  <h2>Firmware update</h2>
  <div class="sub">AP: SDG-CYD-OTA / 192.168.4.1 (pass 12345678)</div>
  <form id="upform">
    <label for="bin">Select .bin file (app slot 1.85 MB)</label>
    <input type="file" id="bin" name="firmware" accept=".bin" required>
    <p><button class="primary" id="upbtn" type="submit">Upload &amp; Update</button></p>
  </form>
  <progress id="prog" value="0" max="100"></progress>
  <div id="stat">Ready</div>
</div>

<div class="card">
  <h2>AF LOG matrix 12 x 8</h2>
  <div class="tabs">
    <button data-mode="0" class="on">AFR</button>
    <button data-mode="1">IGN</button>
    <button data-mode="2">INJ</button>
    <button id="refresh">Refresh</button>
  </div>
  <div class="tablewrap"><table><thead><tr id="head"></tr></thead><tbody id="body"></tbody></table></div>
  <div class="meta" id="meta"></div>
</div>

<div class="card row">
  <a class="button" href="/aflog.csv" download><button type="button">Download AF LOG (.CSV)</button></a>
  <button class="danger" id="reboot">Reboot Display</button>
</div>

<script>
const FW = document.getElementById('fw');
const prog = document.getElementById('prog');
const stat = document.getElementById('stat');
const head = document.getElementById('head');
const body = document.getElementById('body');
const meta = document.getElementById('meta');
const TPS = [0,5,10,20,35,50,75,100];
const BINS = [1000,1500,2000,2500,3000,4000,5000,6000,7000,8000,9000,10000];
const NAMES = ['AFR','IGN','INJ'];
let mode = 0;

function fmt(v){ return (v === null || v === undefined) ? '--' : v.toFixed(2); }

async function load(){
  try{
    const r = await fetch('/aflog.json', {cache:'no-store'});
    if (!r.ok) throw new Error('HTTP ' + r.status);
    const j = await r.json();
    FW.textContent = 'firmware ' + j.fw + ' (' + j.build + ')';
    head.innerHTML = '<tr><th>RPM / TPS</th>' + TPS.map(t => '<th>' + t + '</th>').join('') + '</tr>';
    body.innerHTML = '';
    const m = j.modes.find(x => x.name === NAMES[mode]);
    const rows = m.cells;
    for (let r = 0; r < 12; r++){
      const tr = document.createElement('tr');
      const th = document.createElement('th');
      th.textContent = (r === 11) ? '10000+' : BINS[r];
      tr.appendChild(th);
      for (let c = 0; c < 8; c++){
        const td = document.createElement('td');
        const cell = rows[r * 8 + c];
        if (!cell || cell[0] === null){ td.className = 'empty'; td.textContent = '--'; }
        else { td.textContent = fmt(cell[0]); td.title = cell[1] + ' samples'; }
        tr.appendChild(td);
      }
      body.appendChild(tr);
    }
    meta.textContent = NAMES[mode] + ': ' + m.active + ' active cells, ' + m.samples + ' samples';
  }catch(e){ meta.textContent = 'AF LOG unavailable: ' + e; }
}

document.querySelectorAll('.tabs button').forEach(b => {
  b.onclick = () => {
    document.querySelectorAll('.tabs button').forEach(x => x.classList.remove('on'));
    b.classList.add('on');
    mode = parseInt(b.dataset.mode, 10);
    load();
  };
});
document.getElementById('refresh').onclick = load;

document.getElementById('upform').addEventListener('submit', ev => {
  ev.preventDefault();
  const file = document.getElementById('bin').files[0];
  if (!file){ stat.textContent = 'Choose a .bin file first'; return; }
  const xhr = new XMLHttpRequest();
  prog.value = 0;
  stat.textContent = 'Uploading 0%';
  xhr.upload.onprogress = e => {
    if (e.lengthComputable){
      const p = Math.min(100, Math.round(e.loaded / e.total * 100));
      prog.value = p;
      stat.textContent = 'Uploading ' + p + '% (' + e.loaded + ' / ' + e.total + ' bytes)';
    }
  };
  xhr.onload = () => {
    if (xhr.status >= 200 && xhr.status < 300){ prog.value = 100; stat.textContent = 'Upload complete - display rebooting...'; }
    else stat.textContent = 'Upload failed (HTTP ' + xhr.status + ')';
  };
  xhr.onerror = () => { stat.textContent = 'Upload failed (network)'; };
  xhr.open('POST', '/update');
  xhr.send(new FormData(document.getElementById('upform')));
});

document.getElementById('reboot').onclick = () => {
  if (!confirm('Reboot the display now?')) return;
  fetch('/reboot', {method:'POST'}).finally(() => { stat.textContent = 'Rebooting...'; });
};

load();
</script></body></html>)HTML";

static void handleRoot() { otaServer->send(200, "text/html", PAGE_HTML); }

static void handleNotFound() { otaServer->send(404, "text/plain", "Not found"); }

static void handleReboot() {
  otaServer->send(200, "text/plain", "REBOOTING");
  otaRebootPending = true;
}

// OTA streaming hook. Runs from the WebServer task/callback; only the shared
// progress counter is touched here, LVGL is painted by sgOtaTask() in loop().
static void handleUpload() {
  HTTPUpload &up = otaServer->upload();
  sgWatchdogReset();

  switch (up.status) {
    case UPLOAD_FILE_START: {
      otaProgressPct = 0;
      otaFail = false;
      otaError[0] = '\0';

      // Refuse a .bin larger than the next OTA slot before opening the update.
      const size_t incoming = up.totalSize;
      const esp_partition_t *nextPart = esp_ota_get_next_update_partition(nullptr);
      const size_t slotSize = nextPart ? nextPart->size : 0U;
      if (nextPart == nullptr) {
        otaFail = true;
        snprintf(otaError, sizeof(otaError), "NO OTA PARTITION");
      } else if (incoming == 0U || incoming > slotSize) {
        otaFail = true;
        snprintf(otaError, sizeof(otaError), "BIN TOO BIG: %u > %u",
                 (unsigned)incoming, (unsigned)slotSize);
        Update.abort();
      } else if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        otaFail = true;
        snprintf(otaError, sizeof(otaError), "Update.begin: %u", (unsigned)Update.getError());
      }
      break;
    }

    case UPLOAD_FILE_WRITE:
      if (!otaFail) {
        const size_t written = Update.write(up.buf, up.currentSize);
        sgWatchdogReset();
        if (written != up.currentSize) {
          otaFail = true;
          snprintf(otaError, sizeof(otaError), "Update.write: %u", (unsigned)Update.getError());
          Update.abort();
        }
      }
      if (up.totalSize > 0) {
        uint32_t pct = (uint32_t)(((uint64_t)up.currentSize * 100ULL) / (uint64_t)up.totalSize);
        if (pct > 100U) pct = 100U;
        otaProgressPct = pct;
      }
      break;

    case UPLOAD_FILE_END:
      if (!otaFail) {
        if (Update.end(true)) otaCommitPending = true;
        else {
          otaFail = true;
          snprintf(otaError, sizeof(otaError), "Update.end: %u", (unsigned)Update.getError());
        }
      }
      otaProgressPct = 100U;
      sgWatchdogReset();
      break;

    case UPLOAD_FILE_ABORTED:
      if (!otaFail) Update.abort();
      otaFail = true;
      otaProgressPct = 0U;
      break;

    default:
      break;
  }
}

static void handleUpdateDone() {
  if (otaFail) {
    otaServer->send(500, "text/plain", String("UPDATE FAILED: ") + otaError);
    return;
  }
  otaServer->send(200, "text/plain", "UPDATE OK - REBOOTING");
}

// ==============================================================================
// PUBLIC API
// ==============================================================================
bool otaModeActive() { return otaActive; }

// IO35 raw poll (sgButtonTask() is deliberately skipped in OTA mode so the
// button cannot navigate pages behind the OTA screen). 0.8 s hold = exit/reboot.
static void otaPollExitButton() {
  const bool held = (digitalRead(BOOT_BUTTON_PIN) == HIGH);  // SG_BUTTON_ACTIVE_HIGH
  if (held) {
    if (!otaBtnPrevHeld) {
      otaBtnPrevHeld = true;
      otaBtnDownMs = millis();
    }
    if ((uint32_t)(millis() - otaBtnDownMs) >= OTA_EXIT_HOLD_MS) otaExitRequested = true;
  } else {
    otaBtnPrevHeld = false;
  }
}

// Tear down AP/server/LVGL and schedule a clean restart (exit/reboot).
static void otaTeardown() {
  otaExitRequested = false;
  if (otaServerUp) {
    otaServer->stop();
    otaServerUp = false;
  }
  delete otaServer;
  otaServer = nullptr;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  if (otaRoot) {
    lv_obj_del(otaRoot);
    otaRoot = nullptr;
  }
  otaResetUiPointers();
  otaActive = false;
  otaCommitPending = false;
  otaFail = false;
  otaError[0] = '\0';
  otaProgressPct = 0;
  otaResetButtonState();
  otaRebootPending = true;
}

// ==============================================================================
// sgOtaWeb - public OTA portal API
// ==============================================================================
namespace sgOtaWeb {

// Request a clean exit/reboot from the OTA screen or IO35 hold.
void exitPortal() {
  if (otaActive) otaExitRequested = true;
}

// Called from Page 4 (OTA / WEB button) or the 0.8 s IO35 hold path.
bool startPortal() {
  if (otaActive) return true;

#if SG_ENABLE_OTA_PARTITION
  if (!otaServer) otaServer = new WebServer(OTA_PORT);

  // 1) BLE off first: the 2.4 GHz radio and heap are dedicated to Wi-Fi AP.
  //    sgBleDisconnect() also stops any active scan and marks telemetry lost.
  sgBleDisconnect();
  otaResetButtonState();

  // 2) LVGL status screen (built once; never blocks the loop)
  otaBuildScreen();

  // 3) Wi-Fi AP + web server on port 80
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                    IPAddress(255, 255, 255, 0));
  const bool apOk = WiFi.softAP(OTA_SSID, OTA_PASS);

  otaServerUp = apOk;
  if (apOk) {
    otaServer->on("/", HTTP_GET, handleRoot);
    otaServer->on("/aflog.json", HTTP_GET, handleAfLogJson);
    otaServer->on("/aflog.csv", HTTP_GET, handleAfLogCsv);
    otaServer->on("/update", HTTP_POST, handleUpdateDone, handleUpload);
    otaServer->on("/reboot", HTTP_POST, handleReboot);
    otaServer->onNotFound(handleNotFound);
    otaServer->begin();
  }

  otaActive = true;
  otaProgressPct = 0;
  otaFail = false;
  otaError[0] = '\0';
  otaLastPaintMs = 0;
  otaSetStatus(apOk ? "READY - WAITING FOR .BIN UPLOAD" : "AP START FAILED",
               apOk ? OTA_AMBER : OTA_RED);

  SG_PRINT("[OTA] AP mode: ");
  SG_PRINTLN(OTA_SSID);
  SG_PRINTLN("       192.168.4.1:80 (BLE off, AP only)");

  return apOk;
#else
  // OTA partitions disabled: show the reason but never start Wi-Fi AP/Update.
  otaBuildScreen();
  otaActive = true;
  otaServerUp = false;
  otaSetStatus("OTA DISABLED (3MB V3)", OTA_RED);
  SG_PRINT("[OTA] partition disabled: ");
  SG_PRINTLN("OTA DISABLED (3MB V3)");
  return false;
#endif
}

// Called from main.cpp loop() every pass. Non-blocking: polls the WebServer,
// paints the LVGL progress bar, and performs the deferred restart/exit.
void tick() {
  if (otaRebootPending) {
    delay(OTA_REBOOT_DELAY_MS);
    esp_restart();
  }
  if (!otaActive) return;

  // Poll IO35 even when AP startup failed/disabled, so 0.8s hold exits/reboots.
  otaPollExitButton();

  if (otaExitRequested) {
    otaTeardown();
    return;
  }
  if (!otaServerUp) return;

  otaServer->handleClient();
  sgWatchdogReset();

  // LVGL paint on the main loop only (upload hook may run in the server task)
  const uint32_t now = millis();
  if ((uint32_t)(now - otaLastPaintMs) >= OTA_PAINT_MS) {
    otaLastPaintMs = now;
    otaPaintProgress(otaFail ? 0U : otaProgressPct);
  }

  if (otaCommitPending) {
    otaCommitPending = false;
    otaSetStatus("COMMIT OK - REBOOTING...", OTA_GREEN);
    delay(OTA_REBOOT_DELAY_MS);
    esp_restart();
  }

  if (otaFail) otaSetStatus(otaError, OTA_RED);
}

} // namespace sgOtaWeb

// Backwards-compatible global entry points used by Page 4 / main.cpp.
void sgOtaEnterMode() { (void)sgOtaWeb::startPortal(); }
void sgOtaTask() { sgOtaWeb::tick(); }
inline void sgOtaExitMode() {
  if (otaModeActive()) sgOtaWeb::exitPortal();
}