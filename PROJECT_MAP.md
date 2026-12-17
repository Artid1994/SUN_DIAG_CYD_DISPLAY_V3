# SUN DIAG CYD DISPLAY V3 — Code Index & Line Map

> บันไดดูไฟล์/ส่วนโค้ดสำหรับ `SUN_DIAG_CYD_DISPLAY_V3` เวอร์ชัน `v3.5.0-frameless-12row` (tag ที่ `dfb2367`)
> Bilingual Thai/Engineering code index and line map for `SUN_DIAG_CYD_DISPLAY_V3`.

All line numbers below are measured from the working tree at `v3.5.0-frameless-12row` (`dfb2367`); `wc -l`, `grep -n` anchors. If the tree changes, re-measure; do not rely on this document alone.

---

## 1. Complete Directory Tree / ไดเรกทอรีทั้งหมด

```text
SUN_DIAG_CYD_DISPLAY_V3/
├── README.md                                  (this project's Thai/English overview)
├── PROJECT_MAP.md                             (this code index / line map)
├── platformio.ini                             (82 lines; esp32dev, huge_app, no OTA post-script, LVGL/NimBLE deps)
├── huge_app.csv                               (6 lines; active app0 0x10000/0x300000 3 MB + spiffs/coredump)
├── partitions_ota.csv                         (4 lines; legacy dual-slot table, no longer active)
├── .gitignore                                 (build artifacts, logs, backups ignored)
├── scripts/
│   └── post_upload_ota1.py                    (24 lines; legacy helper, disabled/commented out)
├── tools/
│   ├── make_assets_v3.py                      (120 lines; asset generation helper)
│   └── verify_assets_v3.py                    (38 lines; asset verification helper)
├── src/
│   ├── 00_SG_Config.h                         (347 lines; version/build policy/pins/timeouts)
│   ├── 01A_SG_VehicleData.h                   (45 lines; vehicle data types)
│   ├── 01_SG_Model.h                          (304 lines; page/connection/profile/value enums + globals)
│   ├── 02_SG_BleClient.h                      (680 lines; BLE client, JSON parser, telemetry reset)
│   ├── 05_SG_DTC.h                            (141 lines; DTC read/clear/status)
│   ├── 06_SG_Engine.h                         (113 lines; engine/K-Line polling helpers)
│   ├── 07A_SG_BootAnimation.h                 (293 lines; boot animation)
│   ├── 07E_SG_Page5_Drag_V2.h                 (2 lines; stub/include)
│   ├── 07F_SG_Page6_AfLog_V2.h                (772 lines; AF LOG matrix Page 6, 12 rows / 96 cells per mode)
│   ├── 07_SG_UI.h                             (2,223 lines; LVGL theme/driver/page wrappers)
│   ├── 07_SG_UI_V2_ALL.h                      (3,407+ lines; Pages 1–5 UI + page lock/DTC setup; Page 4 slot 4 = disabled TUNE placeholder)
│   ├── 09_SG_Input.h                          (861 lines; button/touch, page lock, auto DTC task)
│   ├── 10_SG_OTA.h                            (745 lines; OTA guard/page/portal code; dual-slot enabled)
│   ├── 11_SG_Backlight.h                      (189 lines; backlight/LDR helper)
│   ├── 12_SG_NVStorage.h                      (283 lines; settings defaults/load/save/factory reset)
│   ├── 13_SG_Timings.h                        (67 lines; timing constants)
│   ├── 15_SG_Watchdog.h                       (58 lines; watchdog)
│   ├── 16_SG_Language.h                       (386 lines; languages/text/AFR scaling helper)
│   ├── 17_SG_BootSlot.h                       (25 lines; boot slot/OTA policy)
│   ├── 21_SG_FontThai14.cpp                   (798 lines; **policy-excluded content** — count only)
│   ├── 22_SG_FontSpeed64.c                    (1,398 lines; **policy-excluded content** — count only)
│   ├── 23_SG_DTC_Database.h                   (217 lines; DTC EN/TH database, Thai formatter + UTF-8 truncator)
│   ├── 25_SG_SmartHealth.h                    (201 lines; system health/banner)
│   ├── 26_SG_UX_Adjustments.h                 (32 lines; UX tweaks)
│   ├── lv_conf.h                              (141 lines; LVGL config)
│   ├── main.cpp                               (320 lines; setup/loop/touch/backlight/BLE calls)
│   └── assets/
│       ├── 07B_SG_RacingPage1Asset.h           (787,490 bytes; **policy-excluded** — not read)
│       ├── 07C_SG_RacingPage1DayAsset.h         (787,502 bytes; **policy-excluded** — not read)
│       └── 07D_SG_BluetoothIconAsset.h          (4,093 bytes; small icon asset)
├── lib/
│   └── BLE_Legacy/                            (60 tracked files)
│       ├── library.properties
│       └── src/                               (BLE2901/2902/2904, BLEClient/Service/Characteristic,
│                                             BLEScan/AdvertisedDevice, BLEAddress/UUID/Value, HID, etc.)
└── .pio/                                      (build output; ignored by git)
```

**ไทย/English:** `src/assets/07B_*` และ `07C_*` เป็น asset/font/ภาพใหญ่ตามนโยบายโปรเจกต์ — จำนวนบรรทัด/ขนาดถูกนับแต่ไม่ได้อ่านเนื้อหา; `21_*`/`22_*` ก็เช่นเดียวกัน  
**English:** `07B_*`/`07C_*` are large policy-excluded assets; only line/size counts were recorded. `21_*`/`22_*` follow the same policy.

Tracked source total: 13,950 lines across `src/` excluding `src/assets/*` (all tracked `src` including the three asset blobs is 26,828). `README.md`/`PROJECT_MAP.md` are documentation, not firmware.

---

## 2. File-by-File Module Table / ตารางโมดูล

| File / ไฟล์ | Lines | Role / บทบาท |
|---|---:|---|
| `src/00_SG_Config.h` | 347 | Version/build policy, `SG_ENABLE_OTA_PARTITION 0` 79, pins, backlight/LDR/button config, timeouts; `SG_FIRMWARE_VERSION` 60–70, pins 95–147 |
| `src/01A_SG_VehicleData.h` | 45 | Vehicle data structs/profile inputs |
| `src/01_SG_Model.h` | 304 | Page enum 3–10, `SG_PAGE_COUNT=6`, connection health, profiles, value IDs, `GaugeSettings`/globals 210–304; `sgGaugeSettings` at 219 |
| `src/02_SG_BleClient.h` | 680 | BLE client/parser/notifier; `sgBleParseJsonLine` 131–350, notify callback 351, scan 431, connect 449, send 513, reset ECU 529, reset all 576, begin 584, task 596–646, disconnect 647–667 |
| `src/05_SG_DTC.h` | 141 | DTC status/read/clear; `sgDtcRead` 100–118, `sgDtcClear` 120–139 |
| `src/06_SG_Engine.h` | 113 | Engine/K-Line polling and transition helpers; stubs removed in v3.2 |
| `src/07A_SG_BootAnimation.h` | 293 | Boot animation driver/timer |
| `src/07E_SG_Page5_Drag_V2.h` | 2 | Stub that includes the real Page 5 implementation |
| `src/07F_SG_Page6_AfLog_V2.h` | 772 | AF LOG matrix: mode enum, `AfCell`, capture, follow/highlight, build/update/teardown |
| `src/07_SG_UI.h` | 2,223 | LVGL theme/driver and page wrapper; `sgLvBuildPage` 1323–1391, `sgLvUpdateCommon` 1393+ |
| `src/07_SG_UI_V2_ALL.h` | 3,407+ | Pages 1–5 UI, 6-mode theme (0–5), calibration, settings, page lock, OTA declarations; Page 4 slot 4 disabled `TUNE` placeholder; see §3 |
| `src/09_SG_Input.h` | 861 | Input/button/touch/hold, page lock gate, auto DTC task; `sgSetPage` 214–252, `sgAutoDtcTask` 702–716, `sgButtonTask` 718–861 |
| `src/10_SG_OTA.h` | 745 | OTA guard/portal code retained but disabled at runtime via `SG_ENABLE_OTA_PARTITION 0`; size pre-check, IO35 0.8 s exit, `sgOtaExitMode`; `ota_poll` at 711 |
| `src/11_SG_Backlight.h` | 189 | Backlight/LDR helper; dead wrapper removed |
| `src/12_SG_NVStorage.h` | 283 | `sgauge_cfg` defaults/load/save/factory reset; `sgSettingsLoad` 47+, sanitize `theme` 60–61, saves 131/179, factory reset 235–260 |
| `src/13_SG_Timings.h` | 67 | Timing constants |
| `src/15_SG_Watchdog.h` | 58 | Watchdog |
| `src/16_SG_Language.h` | 386 | Languages/text, `SgFuelType`, `sgThemeMode` 226, `sgFuelScaledAfr()` 220–223, DTC action page |
| `src/17_SG_BootSlot.h` | 25 | Boot slot/OTA policy; disabled via `SG_ENABLE_OTA_PARTITION 0` |
| `src/21_SG_FontThai14.cpp` | 798 | Thai font asset — policy-excluded; count only |
| `src/22_SG_FontSpeed64.c` | 1,398 | 64 px speed font — policy-excluded; count only |
| `src/23_SG_DTC_Database.h` | 217 | DTC definitions EN/TH, Thai formatter, 160-byte caller contract, UTF-8-safe truncation, `UNKNOWN DTC`/raw parsing |
| `src/25_SG_SmartHealth.h` | 201 | System health/RX quality/banner; `sgSmartHealthTask` 74–199 |
| `src/26_SG_UX_Adjustments.h` | 32 | UX tweaks; `#undef`/`#define` consistency |
| `src/lv_conf.h` | 141 | LVGL 8.3.11 configuration |
| `src/main.cpp` | 320 | Includes/setup/loop/touch/backlight/BLE/DTC/input calls; `setup()` 184–221, `loop()` 222–297 |
| `platformio.ini` | 82 | Build env/partition/LDFF/lib deps; `huge_app.csv`, no OTA post-script |
| `huge_app.csv` | 6 | Active partition table: app0 0x10000/0x300000 (3 MB), spiffs 0x310000/0xE0000, coredump 0x3F0000/0x10000 |
| `partitions_ota.csv` | 4 | Legacy dual-slot/otadata table (`ota_0` 0x10000/0x1F0000; `ota_1` 0x200000/0x1F0000), no longer active |
| `scripts/post_upload_ota1.py` | 24 | Legacy post-upload helper (mirrors `firmware.bin` to `ota_1` at 0x200000); disabled/commented out |
| `tools/make_assets_v3.py` | 120 | Asset generation helper |
| `tools/verify_assets_v3.py` | 38 | Asset verification helper |
| `lib/BLE_Legacy/src/*` | 60 tracked files | Vendored legacy BLE library |

**ไทย/English:** แถว `21_*`/`22_*` และ `src/assets/07B_*`/`07C_*` เป็น "count-only" ตามนโยบาย; ไม่ต้องอ่านเนื้อหาเพื่อเขียนโค้ด  
**English:** Those asset/font rows are count-only; do not read their contents for documentation or edits.

---

## 3. `07_SG_UI_V2_ALL.h` — Detailed Line Map / แผนรายละเอียด

File: **3,407 lines**.

### Header / ส่วนหัว
- Lines **1–50**: includes/macros/policy.
- Lines **51–489**: `[SEC-01]`.
- Lines **490–957**: `[SEC-02]`.
- Lines **958–1257**: `[SEC-03]`.
- Lines **1258–1488**: `[SEC-04]`.
- Lines **1489–2517**: `[SEC-05]`.
- Lines **2518–3407**: `[SEC-06]`.

**ไทย/English:** Header TOC (lines 9–14) is stale; these measured `[SEC]` ranges are authoritative.

### `sgThemeV3` / ธีมและ UI พื้นฐาน
- Namespace **53–489** (`sgThemeV3`).
- `effectiveThemeMode()` **99**, `isDayLocked()` **104**, color palette **109–229**, `paletteChanged()` **232**, `refresh()` **245**.
- Widgets **178–314** (page/card/header/bar widgets).
- `sgBannerPaint()` **388**, `sgBannerAttach()` **437**.
- `sgSmartHealthBannerUpdate()` **461**.
- `sgRequestPage()` **465** (queues page).
- `sgSwipeHandler()` **480** (swipe detection/forward to pages).
- `sgUiShowNoticeText()` **40**; `sgUiShowNotice()` **41** (prototype/body as used by page code).
- `sgPageLockBypass` / page-lock notification helpers are in `09_SG_Input.h`, not this file.

### `[SEC-02] Page 1 — GAUGE` / หน้า 1 GAUGE
- Namespace `sgPage1V2` **500–957**.
- Calibration/modal: **536–617**.
- `build()` **668**, `update()` **810**, reload/save **949**.
- Teardown/cleanup **627**.

### `[SEC-03] Page 2 — LIVE 18` / หน้า 2 LIVE 18
- Namespace `sgPage2V2` **961–1257**.
- Helpers/formatters **990–1055**.
- Teardown **1066**, `build()` **1079**, `update()` **1137**.
- AFR display uses scaled `afrDisplay` in warn/crit blocks **1185–1207** (with `07_SG_UI_V2_ALL.h` AFR alert handling).

### `[SEC-04] Page 3 — DTC DIAG` / หน้า 3 DTC DIAG
- Namespace `sgPage3V2` **1261–1487**.
- Helpers/read/clear helpers **1286–1359**.
- Teardown **1361**, `build()` **1370**, `update()` **1412**; Thai formatter/`sg_font_thai_14`/160-byte buffers inside `update()` **1412–1487**.
- `sgOtaWeb` namespace **1498** (at SEC-05 boundary).

### Page 3 — Thai DTC Diagnostics / หน้า 3 — DTC แบบไทย
- `sgPage3V2` **1261–1487**; `update()` **1412–1487** uses `&sg_font_thai_14`, `char list[P3_MAX_LINES * 160 + 1]` and `formatted[160]`.
- `src/23_SG_DTC_Database.h` **217 lines**: 42 entries / 25 unique Honda `MAIN-SUB` codes; `sgDtcTruncateUtf8()` at **95**, lookup at **160–169**, `sgDtcFormatLine()` at **191–217**.
- `sgDtcFormatLine()` accepts both `"UNKNOWN DTC"` and raw C2 code strings, emits `MM-SS [ปัจจุบัน]/[ค้างจำ] sensorTH (faultTH)`, and falls back to `รหัสไม่ทราบชนิด`.
- 42/42 current entries: zero `...` truncation, zero broken UTF-8, max 287.1 px width < 300 px; Thai empty/BLE states are included (`ไม่พบรหัสเสียในระบบ`, `เปิดกุญแจ ดับเครื่อง แล้วกดอ่านโค้ด`, `โหมดรับข้อมูล BLE (อ่านอย่างเดียว)`, etc.).
- Safety locks (`rpm > 0`, `clearUsedThisIgnition`, `teardown()`, swipe) remain unchanged.

### `[SEC-05] Page 4 — SETTINGS` / หน้า 4 SETTINGS
- Page 4 namespace `sgPage4V2` **1502–2251**.
- Page 4 helpers/events **1504–2251**; teardown **1553**, `update()` declaration **1695**, `p4ThemeText()` **1660** (`case 5` HRC), event handlers **1694–1800**, `p4Action()` **1907**, `p4CycleSetting()` **1966**, `build()` **2038**, `update()` **2143**, `onTap()` **2197**, `onLongPress()` **2235**.
- `sgOtaWeb` declarations **1498–1501**; definitions live in `10_SG_OTA.h` (`sgOtaEnterMode` **742**, `sgOtaTask` **743**, `sgOtaExitMode` **744–746**). Page 4 action `idx 11` (`P4_ROWS+3`) is now the disabled `TUNE` placeholder at **2236–2239** and returns without calling `startPortal()`; OTA portal code remains in `10_SG_OTA.h`, disabled at runtime by `SG_ENABLE_OTA_PARTITION 0`.
- `sgHoldOverlayV2` **2257–2517**: hide **2276**, build **2284**, apply **2339**, update **2359**.
- Forward declaration `namespace sgPage5V2` **2252–2255** (not the implementation).
- 6-mode theme: `effectiveThemeMode()` **99**, `isDayLocked()` **104**, `paletteChanged()` **232**, brightness cycle `% 6U` at **1038** and **1977**; `p4ThemeText()` maps 0–5, `case 5: "HRC"` at **1667**.

### `[SEC-06] Page 5 — GPS DRAG` / หน้า 5 GPS DRAG
- `sgPage5SwipeHandler()` **2527**.
- Implementation namespace `sgPage5V2` **2537–3407**.
- `NVS_NS = "sgauge_cfg"` **2540**; drag keys are loaded/saved in the Page 5 block (same `sgauge_cfg` namespace).
- Hold claim/handle: `handleHold()` **2886**; `backgroundTick()` **2910**.
- Top bar/status **3023–3095**, teardown **3158**, `build()` **3172**, `update()` **3268**, `init()` **3405**.
- `flushPending()` is intended for `loop()`/manual calls, not LVGL timers or BLE callbacks (see comment at **2683–2687**).

**ไทย/English:** ขีดเส้น/ช่วง `[SEC]` ใช้กำหนดหน้า/ฟีเจอร์ ไม่ใช่ `07E` (stub) หรือ `07F` (Page 6)  
**English:** Use the `[SEC]` ranges as the canonical page/feature boundaries; `07E` is a stub and `07F` is Page 6.

---

## 4. Key Functions / ฟังก์ชันสำคัญ

| Function | File | Lines | Notes |
|---|---|---:|---|
| `sgBleParseJsonLine` | `02_SG_BleClient.h` | 131–350 | Bounded JSON field scanner; no dynamic JSON |
| `sgBleDisconnect` | `02_SG_BleClient.h` | 647–667 | Resets partial line/lineLen and disconnects |
| `sgSetPage` | `09_SG_Input.h` | 214–252 | Page navigation; lock gate; no visual/coordinate change |
| `sgSetPageUnlocked` | `09_SG_Input.h` | 254–258 | Internal factory-reset bypass |
| `sgAutoDtcTask` | `09_SG_Input.h` | 702–716 | One-shot after ECU stable/rpm 0; reset on disconnect |
| `sgDtcRead` | `05_SG_DTC.h` | 100–118 | DTC read with busy/timeout handling |
| `sgDtcClear` | `05_SG_DTC.h` | 120–139 | Clear gated by rpm/battery/readOk/cooldown/timeout |
| `sgSettingsLoad` | `12_SG_NVStorage.h` | 47+ | Load NVS + sanitize; 105/15.5/11.5 defaults |
| `sgFactoryResetAllSettings` | `12_SG_NVStorage.h` | 235–260 | NVS/runtime reset incl. gauge thresholds |
| `sgSmartHealthTask` | `25_SG_SmartHealth.h` | 74–199 | Health/banner with dynamic settings thresholds |
| `sgLvBuildPage` | `07_SG_UI.h` | 1323–1391 | Page wrapper dispatch |
| `sgLvUpdateCommon` | `07_SG_UI.h` | 1393+ | Common LVGL update |
| `sgThemeV3` | `07_SG_UI_V2_ALL.h` | 53–489 | Theme/palette/banner/request/swipe; 6-mode effective mode 99, DAY gate 104, palette hash 232 |
| `sgPage1V2` | `07_SG_UI_V2_ALL.h` | 500–957 | GAUGE; build 668, update 810 |
| `sgPage2V2` | `07_SG_UI_V2_ALL.h` | 961–1257 | LIVE 18; build 1079, update 1137 |
| `sgPage3V2` | `07_SG_UI_V2_ALL.h` | 1261–1487 | DTC Thai formatting / 160-byte UTF-8; build 1370, update 1412 |
| `sgPage4V2` | `07_SG_UI_V2_ALL.h` | 1502–2251 | SETTINGS; build 2038, update 2143, OTA action 1962 |
| `sgPage5V2` | `07_SG_UI_V2_ALL.h` | 2537–3407 | GPS DRAG; build 3172, update 3268, init 3405 |
| `sgHoldOverlayV2` | `07_SG_UI_V2_ALL.h` | 2257–2517 | Page 5/hold overlay; hide 2276, build 2284, apply 2339 |
| `sgOtaEnterMode` / `sgOtaTask` / `sgOtaExitMode` | `10_SG_OTA.h` | 742–746 | OTA portal entry/tick/clean exit; `exitPortal()` 640 |
| `sgDtcTruncateUtf8` / `sgDtcFormatLine` | `src/23_SG_DTC_Database.h` | 95–217 | Thai formatter, 160-byte caller contract, UTF-8-safe truncation, `UNKNOWN DTC`/raw parsing |
| `07F_SG_Page6_AfLog_V2.h` | `src/07F_...` | 1–772 | AF LOG Page 6 |

**ไทย/English:** `sgSettingsLoadAll` ไม่มีจริงในโค้ด; จุดเข้าคือ `sgSettingsLoad()` ที่ `12_SG_NVStorage.h:47`  
**English:** There is no `sgSettingsLoadAll()`; the actual entry is `sgSettingsLoad()` at `12_SG_NVStorage.h:47`.

---

## 5. NVS Key Reference / ตารางค่า NVS

All settings/drag values are in namespace **`sgauge_cfg`** (`V2_NVS_NS`, `07_SG_UI_V2_ALL.h:502`; `NVS_NS`, line **2540**). There is **no separate `sgauge_drag` namespace** in this tree — drag keys live in `sgauge_cfg`.

### `12_SG_NVStorage.h` (general settings)

| Key | Type | Default | Write |
|---|---|---:|---|
| `bright` | uint8 | 0 AUTO / 1–5 fixed | Page 4 |
| `theme` | uint8 | 0 AUTO, 1 NIGHT, 2 DAY, 3 RACING, 4 NEON, 5 HRC (0–5) | Page 4 |
| `lang` | uint8 | 0 TH, 1 EN | Page 4 |
| `page_lock` | bool | false | Page 4 |
| `auto_dtc` | bool | true | Page 4 |
| `smooth` | uint8 | 0–4 | Page 4 |
| `fuel` | uint8 | 0 = 95 (1 = E20, 2 = E85) | Page 4 |
| `fuel91` | bool | false | Page 4 |
| `accent` | uint8 | 0–8 | Page 4 |
| `app_trust` | bool | false | Page 4 |
| `page` | uint8 | 0–5 sanitized | boot/Page 4 |
| `bt_mon` | bool | — | write-only/stale (not read in current path) |
| `wifi_ssid` / `wifi_pass` | string | — | dead helpers, no caller |
| `drag_top_spd` | float | 0 | Page 5 |
| `drag_best_60` | float | 0 | Page 5 |
| `drag_best_100` | float | 0 | Page 5 |
| `drag_top_rpm` | uint32 | 0 | Page 5 |
| `drag_top_afr` | float | 0 | Page 5 |
| `drag_best_201` | float | 0 | Page 5 |
| `drag_best_trap` | float | 0 | Page 5 |

**ไทย/English:** `page_lock` บังคับบล็อกเปลี่ยนหน้า; `fuel`/`fuel91` ใช้ scale AFR; `auto_dtc` สแกนครั้งเดียว; `app_trust` ใช้ gating; `bt_mon`/`wifi_*` ไม่มี caller ปัจจุบัน  
**English:** `page_lock` blocks page changes; `fuel`/`fuel91` scale AFR; `auto_dtc` one-shots; `app_trust` gates. `bt_mon`/`wifi_*` are stale/no caller.

### `07_SG_UI_V2_ALL.h` Page 5 keys

Same namespace, `NVS_NS = "sgauge_cfg"` (line 2540). Load/save/clear at **2708–2812**; `flushPending()` at **2786** is manual/loop-driven with a 2 s delay; `takeFlushForce()` at **2797** is used at 201 m finish. `clearRecords()` removes all seven drag keys.

**ไทย/English:** หน้า 5 เขียน NVS แบบ batch + delay 2 วิ เพื่อลดการเขียน Flash; `takeFlushForce()` บังคับเขียนทันทีเมื่อจบ 201 m  
**English:** Page 5 batches NVS writes with a 2 s delay; `takeFlushForce()` forces a write at 201 m finish.

---

## 6. Quick-Edit Recipes / สูตรแก้ไขด่วน

### Add/modify an UI card
1. Open `07_SG_UI_V2_ALL.h`, identify the page namespace (`sgPage1V2`–`sgPage5V2`) and its `build()`/`update()`.
2. Build new `lv_obj` widgets using the existing `sgThemeV3` helpers/colors; keep the page's layout/coordinate policy.
3. Update `update()` values and `reload()`/`teardown()` lifecycle; call `lv_obj_invalidate`/`lv_timer_handler` only from the UI task.
4. Build; verify Page 1–5 visuals with the existing monitor/UI. Do not touch `07A_SG_BootAnimation.h` or Page 1–5 visual coordinates/colors unless explicitly authorized.

### Add/change a font
1. Check `src/21_SG_FontThai14.cpp` / `src/22_SG_FontSpeed64.c` are policy-excluded; do not read/modify large font arrays.
2. Prefer existing LVGL fonts or a small generated font; if a new asset is required, use `tools/make_assets_v3.py` / `tools/verify_assets_v3.py` and keep the build size within budget.
3. Update `lv_conf.h`/font registration only if the build uses it; rebuild and check Flash/RAM.

### Change alert thresholds
1. `00_SG_Config.h` default `SG_ECT_ALERT_TEMP_C` and `02`/settings defaults must stay consistent (105 / 15.5 / 11.5).
2. `12_SG_NVStorage.h` sanitize/factory reset must reset `ectAlertTempC`, `afrLeanAlertThres`, `afrRichAlertThres`.
3. `25_SG_SmartHealth.h` must read settings with fallbacks; Pages 1/2 use scaled AFR via `sgFuelScaledAfr()`.
4. Rebuild and test with ECT/AFR values just above/below thresholds; verify no stale page value.

### 6-Mode Theme Cycle / ธีม 6 โหมด
1. Page 4 uses `p4ThemeText()` / `p4CycleSetting()`; the runtime enum is 0=AUTO, 1=NIGHT, 2=DAY, 3=RACING, 4=NEON, 5=HRC.
2. `12_SG_NVStorage.h` clamps `sgThemeMode` to `0–5` and persists `theme`; `07_SG_UI_V2_ALL.h` uses `effectiveThemeMode()` / `isDayLocked()` / `paletteChanged()`.
3. `DAY` high-contrast branches (`0xB91C1C` warning, `0xF4F4F4`/`0xFFFFFF` text by context) are active on Pages 1–5; `HRC` maps to the dark theme plus Page 5 accent strips.
4. Rebuild and test AUTO/NIGHT/DAY/RACING/NEON/HRC, including palette rebuild and brightness cycle.

### Active Dual-Slot Wi-Fi Web OTA
1. `partitions_ota.csv` must stay the active table: `board_build.partitions = partitions_ota.csv`; `ota_0` 0x10000/0x1F0000 and `ota_1` 0x200000/0x1F0000 (2,031,616 B each).
2. `SG_ENABLE_OTA_PARTITION 1` enables `17_SG_BootSlot.h` boot-slot locking; `10_SG_OTA.h` guards `/update` and the `SDG-CYD-OTA` AP.
3. `platformio.ini` must enable `extra_scripts = post:scripts/post_upload_ota1.py`; the script mirrors `firmware.bin` to `ota_1` at 0x200000 after the USB write to `ota_0`.
4. `/update` must check `esp_ota_get_next_update_partition(nullptr)` and the incoming size before `Update.begin()`; abort with `BIN TOO BIG` / `NO OTA PARTITION` instead of overflowing.
5. Keep the 0.8 s IO35 hold in `10_SG_OTA.h` before the `!otaServerUp` check, and keep `sgOtaExitMode()` linked (`10` defines it; `07`/`09` only forward-declare it).
6. Build/upload to `/dev/ttyUSB0`, verify both slot readbacks have identical SHA256, and capture serial for `[BOOT] locked current partition`, `[HB] loop ok`, and zero panics.

**ไทย/English:** การแก้อันตราย (alerts/OTA/page lock) ต้อง rebuild+upload+serial ไม่ใช่แค่ build; เก็บ backup ก่อนแก้  
**English:** For alert/OTA/page-lock changes, rebuild/upload/verify serial, and back up before edits.

---

## 7. Documentation Policy / นโยบายเอกสาร

- Large font/asset files (`21_*`, `22_*`, `src/assets/07B_*`, `07C_*`) are counted by lines/size only; content is not read/reproduced.
- `07E_SG_Page5_Drag_V2.h` is a 2-line stub; Page 5 is in `07_SG_UI_V2_ALL.h`.
- The page enum has six values (0–5) including AF LOG, but the primary user-facing guide covers five pages (1–5); Page 6 is advanced.
- Build numbers are from the current `huge_app.csv` / OTA-disabled build: Flash 1,725,203/3,145,728 (54.8%), RAM 85,184/327,680 (26.0%), `firmware.bin` 1,730,032 B; app0 headroom 1,420,525 B.