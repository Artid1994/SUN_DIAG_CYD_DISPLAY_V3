# SUN DIAG CYD DISPLAY — ui-v3.0.0

จอ **BLE client display** บน ESP32-2432S028 (CYD 2.8") แสดงผลจาก `SUN-DIAG-C2-BLE` แบบ read-only
หน้าที่ใช้งาน: **GAUGE / LIVE / DTC / SETTINGS / GPS DRAG** (5 หน้า, `src/02_SG_BleClient.h` เป็นตัวเชื่อม BLE หลัก)

**Version:** `ui-v3.0.0`  
ตำแหน่ง: `src/00_SG_Config.h` → `SG_FIRMWARE_VERSION`, `SG_UI_VERSION_ID`, `SG_BUILD_LABEL`

## V3 upgrade summary

- **Full-width 24-seg RPM + 12-LED shift light** — RPM ครึ่งหน้าจอแบบต่อเนื่อง พร้อม peak marker และไฟเลน shifting 12 อัน (เขียว → เหลือง → แดง)
- **Auto CVT/GEAR detection** — ตรวจเกียร์อัตโนมัติแล้วแสดง `9.5K CVT` หรือ `10.5K GEAR` พร้อม shift RPM ให้เหมาะกับเกียร์
- **Unified `sgThemeV3` ครบทั้ง 5 หน้า** — palette และ top bar เดียวกันทุกหน้า (GAUGE, LIVE 18, DTC DIAG, SETTINGS, GPS DRAG) พร้อมโหมด AUTO / Night / Day / Red
- **Non-blocking NVS** — บันทึก setting แบบ debounce 600 ms และหน้าล่าสุดแบบหน่วงเวลา ไม่บล็อก UI ตอนกดปุ่ม/เปลี่ยนหน้า

## Pages

| หน้า | ชื่อ | เนื้อหา |
|---|---|---|
| 1 | GAUGE | RPM 24-seg + 12-LED shift, GPS speed, AFR, ECT/EOT, TPS/BAT/IGN/INJ, TPS cal |
| 2 | LIVE 18 | ข้อมูลเชิงตัวเลข 18 ค่า |
| 3 | DTC DIAG | อ่าน/ล็อก DTC, auto DTC, clear |
| 4 | SETTINGS | theme, language, brightness, fuel, smooth, accent, page lock, WiFi/OTA |
| 5 | GPS DRAG | top speed, best 60/100, ระยะ/เวลา, เก็บค่าใน NVS |

## Hardware setup

| รายการ | ค่า |
|---|---|
| Board / env | ESP32 Dev Module (`esp32dev`), 240 MHz, 4 MB Flash |
| Display | ILI9341 320×240, SPI 40 MHz |
| TFT pins | `SCLK=14, MOSI=13, MISO=12, CS=15, DC=2, RST=-1` |
| Backlight | `IO21`, active HIGH (PWM ปรับตามแสง) |
| แสงโดยรอบ | LDR `IO34` (`SG_LIGHT_SENSOR_PIN`) |
| ปุ่ม | TTP223 ที่ `IO35` active HIGH (`BOOT_BUTTON_PIN`) |
| Serial monitor | `115200` |
| Partition | `partitions_ota.csv` (`board_build.partitions`) |

libraries: `lvgl 8.x`, `TFT_eSPI`, `NimBLE-Arduino 2.x`, `Preferences`, `WebServer`/`Update`

## BLE client

- เชื่อมอุปกรณ์ชื่อ `SUN-DIAG-C2-BLE` (สแกนตาม name หรือ service UUID)
- Service: `0000fff0-0000-1000-8000-00805f9b34fb` (`0xFFF0`)
- Notify characteristic: `0000fff1-0000-1000-8000-00805f9b34fb` (`0xFFF1`)
- Reconnect ทุก `3000 ms` (`SG_BLE_RECONNECT_MS`)
- รับ JSON telemetry แบบ notify → compose → map ค่าเข้าการ์ดข้อมูล/หน้าปัด
- ตรวจความสดของข้อมูลด้วย `sgLastGoodFrameMs` (GOOD / UNSTABLE / LOST)
- โหมด BLE display ไม่ส่งคำสั่ง K-Line และไม่ล็อกหน้า DTC ด้วย RPM

## โครงสร้างหลัก

```text
SUN_DIAG_CYD_DISPLAY_V2/
├── partitions_ota.csv     <- nvs/otadata/ota_0/ota_1 dual-slot
├── platformio.ini          <- esp32dev + partitions_ota.csv + NimBLE/OTA + build_flags
├── README.md               <- ไฟล์นี้
└── src/
    ├── 00_SG_Config.h      <- version ui-v3.0.0, ขา, config
    ├── 02_SG_BleClient.h   <- NimBLE client + JSON parser
    ├── 07_SG_UI.h          <- dispatch 5 หน้า LVGL
    ├── 07_SG_UI_V2_ALL.h   <- หน้า 1–5 + sgThemeV3 + top bar
    ├── 07E_SG_Page5_Drag_V2.h <- หน้า GPS DRAG
    ├── 09_SG_Input.h       <- ปุ่มเดียว / navigation
    ├── 10_SG_OTA.h         <- dual-slot Web OTA portal
    ├── 12_SG_NVStorage.h   <- setting + debounced NVS save
    └── main.cpp            <- setup/loop และ task หลัก
```

## Build / upload

รันจาก `/home/debian13/Desktop/SUN_DIAG_PROJECT`:

```bash
pio run -d SUN_DIAG_CYD_DISPLAY_V2
pio run -d SUN_DIAG_CYD_DISPLAY_V2 -t upload --upload-port /dev/ttyUSB0
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200```

## V3.1 — Page 6 AF LOG (tag `v3.1.0-aflog`, commit `9eeaf93`)

**หน้าที่ 6 = AF LOG Matrix** เพิ่มเข้ามาในชุด UI 6 หน้า (GAUGE / LIVE 18 / DTC DIAG / SETTINGS / GPS DRAG / AF LOG)
ทำงานเป็น standalone header `src/07F_SG_Page6_AfLog_V2.h` (739 บรรทัด) — build และ teardown เองบน container 320×240 เต็มจอ และถูกเรียนจาก `main.cpp` (init ที่ boot, backgroundTick ทุก loop)

- **เมทริกซ์ 12 × 8 × 3 = 288 เซลล์** เก็บใน RAM:
  - แถว RPM 12 แถว แบบเริ่มจริง: 1000 / 1500 / 2000 / 2500 / 3000 / 4000 / 5000 / 6000 / 7000 / 8000 / 9000 / 10000+ (rpm > 10000 ถูก clamp ลงแถวสุด)
  - คอลัมน์ TPS 8 ค่า: 0 / 5 / 10 / 20 / 35 / 50 / 75 / 100 %
  - 3 โหมด: AFR, IGN (องศาจุดระเบิด), INJ (มิลลิวินาที injectors)
  - แต่ละเซลล์เก็บค่าเฉลี่ยสะสม (sum/count) และจำนวน sample — ไม่มีการ rescale หรือ label zoom
- **การเก็บข้อมูลพื้นหลัง (background logging)** — `backgroundTick()` วิ่งทุก pass ของ `loop()` แม้ Page 6 ไม่เปิดหน้า (`isBuilt == false`) เก็บอย่างเดียวที่ 10 Hz (limit 100 ms) เฉพาะเมื่อ `sgBleIsConnected() && isRecording() && sgGauge.rpm >= 1000`; `update()` วาด widget เท่านั้นและไม่มีโค้ด sampling เพื่อไม่ให้มีจุดเก็บข้อมูลสองแห่ง
- **FOLLOW / highlight** — `rpmRow()` แปลง rpm เรียลไทม์เป็นแถวที่ใกล้ที่สุด (tie ลงแถวล่าง) ใช้ทั้งการ log และการไฮไลต์/FOLLOW จึง cell ที่ active ตรงกับ cell ที่ถูกบันทึก
- **การทำงานกับการสลับหน้า** — `sCell`, ptsCount, isRecording, isFollowing, mode และ viewport เก็บเป็น file-scope static; `teardown()` ลบเฉพาะ container, `build()` วาดค่าเก่า (96 label) ครั้งเดียว; `init()` เท่านั้นที่ reset ที่ boot และปุ่ม CLEAR ของผู้ใช้
- **UI** — tabs AFR / IGN / INJ, ปุ่ม REC (เริ่ม/หยุด), FOLLOW, CLEAR, footer แสดง live RPM/TPS, จำนวน points, สถานะ record และค่าสูงสุดของ mode

## V3.3.0 — dual-slot Web OTA, NimBLE, Page 4 (tag `v3.3.0-web-ota`)
- **Dual-slot OTA** — `partitions_ota.csv` มี `nvs/otadata/ota_0/ota_1`; `src/10_SG_OTA.h` รัน Web Server บน AP/STA พร้อม `/update`, `/aflog.json`, `/aflog.csv`, `/reboot` และ `sgOtaTick()` แบบ non-blocking; `platformio.ini` ใช้ partition นี้
- **NimBLE BLE client** — `02_SG_BleClient.h` ย้ายจาก BLE client เป็น NimBLE-Arduino 2.x; scan/connect/notify/dispose ชี้เป้า `SUN-DIAG-C2-BLE` เดิม
- **Page 4** — unlock ด้วย IO35/สัมผัส 2.0 s, 4 action button ตาม index ที่ถูกต้อง, Thai font สำหรับข้อความที่มี non-ASCII (WIFI OTA/WEB ASCII คง Montserrat10 เพราะ font Thai ไม่มี ASCII), SAVE & EXIT flush NVS ก่อนกลับ GAUGE

## File & Line-Number Table of Contents / สารบัญไฟล์และเลขบรรทัด

### SUN_DIAG_CYD_DISPLAY_V2 root/build

| ไฟล์ | บรรทัด | ส่วน/ฟังก์ชันหลัก (บรรทัด) |
|---|---:|---|
| `partitions_ota.csv` | 4 | nvs/otadata/ota_0/ota_1 dual-slot |
| `platformio.ini` | 79 | esp32dev, partitions_ota.csv, NimBLE/WebServer/Update deps, build flags |

### SUN_DIAG_CYD_DISPLAY_V2/src

| ไฟล์ | บรรทัด | ส่วน/ฟังก์ชันหลัก (บรรทัด) |
|---|---:|---|
| `00_SG_Config.h` | 342 | pin/theme `#define` 47–118, version `SG_FIRMWARE_VERSION` 60–75, build mode 81–113 |
| `01_SG_Model.h` | 304 | `enum SgPage` 3–13 (`SG_PAGE_COUNT = 6`), `SgConnectionHealth` 16, `SgProfileId` 22, `SgValueId` 41, `SgProfile` 112, `SgEcuIdMap` 138, `GaugeData` 146, `DtcData` 196, `GaugeSettings` 210, state vars 237–304 |
| `01A_SG_VehicleData.h` | 45 | โมเดล/ข้อมูลยานพาหนะ (include จาก `01_SG_Model.h`/`main.cpp`) |
| `02_SG_BleClient.h` | 654 | UUID/period 24–40, parse helpers 69–129, `sgBleParseJsonLine` 130–347, notify callback 349, scan/connect ~427–561, `sgBleBeginInternal` 562, `sgBleTask` 574–624, `sgBleDisconnect` 625, `sgBleIsConnected` 643, `sgBleOpenConnectWindow` 647 |
| `05_SG_DTC.h` | 134 | อ่าน/ล็อก DTC และ clear (ฟังก์ชัน DTC) |
| `06_SG_Engine.h` | 122 | เติม/อัปเดตค่า engine (ไม่ได้เปลี่ยนใน commit นี้) |
| `07A_SG_BootAnimation.h` | 445 | แอนิเมชัน boot |
| `07E_SG_Page5_Drag_V2.h` | 2 | stub/include สำนอน (Page 5 อยู่ใน `07_SG_UI_V2_ALL.h`) |
| `07F_SG_Page6_AfLog_V2.h` | 739 | เอกสาร/โมเดลข้อมูล 1–184 (`enum Mode` 118, `struct AfCell` 126, statics 132–171, `kRpmBins` 185), forward decl 256–259, `updateHighlight` 264, `updateRowVisibility` 281–311, `buildControls` 396, `buildGrid` 418, `buildFooter` 463, `selectMode` 479, `toggleRecording` 488, `toggleFollow` 495, `clearAllData` 502, events 510–519, `updateFooter` 521, `syncLive` 543, `build` 576, `backgroundTick` 632, `update` 667, `teardown` 705, `onTap` 716, `onHold08s` 722, API 728–739 |
| `07_SG_UI.h` | 2241 | LVGL driver/theme 49–210, `sgLvBuildGauge` 1008, `sgLvBuildData` 1122, `sgLvBuildDtc` 1167, `sgLvBuildSetting` 1274, `sgLvUpdateGauge` 1748, `sgLvUpdateData` 1882, `sgLvUpdateDtc` 1990, `sgLvUpdateSetting` 2097, dispatch/build 1342–1400 (Page 6 ที่ 1387–1392), Page 6 refresh 2232 |
| `07_SG_UI_V2_ALL.h` | 3242 | `[SEC-01]` shared theme/top-bar 50–425, `[SEC-02]` Page 1 gauge 426–929, `[SEC-03]` Page 2 18 sensor 930–1209, `[SEC-04]` Page 3 DTC 1210–1394, `[SEC-05]` Page 4 settings 1395–2388, `[SEC-06]` Page 5 GPS drag/ECU 2389–3242 (`sgPage5SwipeHandler` 2398, `sgPage5HoldClaim` 2718) |
| `09_SG_Input.h` | 830 | button/touch enum/constants 72–125, `sPage4EditMode` 196, `sgSetPage` 204, tap 433, long 458, `sgButtonTask` 688, 2 s path 753 |
| `10_SG_OTA.h` | 709 | `OTA_PORT` 50, `otaServer` 58, handlers 499–570, `otaTeardown` 594, `startPortal` 624, `sgOtaTick` 669, `sgOtaEnterMode` 709 |
| `11_SG_Backlight.h` | 287 | การจัดการ backlight/LDR |
| `12_SG_NVStorage.h` | 272 | namespace 18, defaults 38–46, `sgSettingsLoad` 47, save page lock 102, BLE 108, brightness 115, language 121, queue last page 128, task 138, save user settings 166, queue save 188, flush 193, app auth 200–226, factory reset 227, WiFi 251–271 |
| `13_SG_Timings.h` | 67 | ค่า timing constant |
| `15_SG_Watchdog.h` | 58 | watchdog |
| `16_SG_Language.h` | 386 | ภาษา/ข้อความ |
| `17_SG_BootSlot.h` | 19 | boot slot |
| `21_SG_FontThai14.cpp` | 798 | **policy-excluded** — ไม่อ่าน/ไม่ส่องเนื้อหา (เฉพาะจำนวนบรรทัด) |
| `22_SG_FontSpeed64.c` | 1398 | ฟอนต์ 64 px ความเร็ว (ใหม่ใน v3.1) |
| `23_SG_DTC_Database.h` | 151 | DTC คู่ EN/TH ตามกลุ่ม (`SG_DTC_GROUP_COMMON`/`LEAD_GIORNO`/`PCX_CLICK`/`WAVE_CUB`), `SgDtcDefinition` 13–20, `DTC()` macro 22, แยก DB 24/50/59/72, unknown = ไม่เดาจึงแสดง UNKNOWN |
| `25_SG_SmartHealth.h` | 192 | สุขภาพระบบ/คุณภาพ rx + banner บนเต็มหน้า (`sgSmartHealthTask` 74, `sgWarningHistoryPush` 46, `sgSmartHealthBannerUpdate` 44) |
| `26_SG_UX_Adjustments.h` | 31 | ปรับแต่ง UX |
| `lv_conf.h` | 141 | ค่า config LVGL |
| `main.cpp` | 304 | includes 16–30, touch 72/127, backlight 93–120, BLE begin 124, core task 130, `setup()` 184, `loop()` 222, `sgUiTaskEarly` 298; `sgPage6V2::init()` 150, `sgPage6V2::backgroundTick()` 212 |

### SUN_DIAG_GAUGE_C2_BLE/c2_firmware

| ไฟล์ | บรรทัด | ส่วน/ฟังก์ชันหลัก (บรรทัด) |
|---|---:|---|
| `src/00_Config.h` | 90 | `FW_VERSION` 10, debug 14–23, pins/baud 30–45 (`KLINE_RX_PIN 7`, `KLINE_TX_PIN 6`, `KLINE_BAUD 10400`), `EcuMap` 47, `ECU_MAP[]` 55–89, `ECU_MAP_N` 90 |
| `src/01_State.h` | 45 | `struct Live` 3–19, `struct Dtc` 20–44 |
| `src/02_KLine_Transport.h` | 116 | checksum 3, sumOk 9, flush 15, readBytes 19, frameFail 29, isCommandAllowed 37, sendFrame 52, klineBegin 97, sendNoReply 106 |
| `src/03_Ecu_Decode.h` | 152 | wakeConnect 3, session 19, hex5 25, detect 30, trim 64, trimP 68, pcxAfr 72, readTable 93, decode 97, ensure 147 |
| `src/04_Dtc_Diag.h` | 111 | dtcClear 3, dtcReadGroup 10, dtcRead 48, dtcClearCmd 71 |
| `src/05_Wireless_Telemetry.h` | 354 | buildJson 15, BLE gap/access 42–103, GATT table 108–130, bleAdvertise 131, callbacks 176–183, initBle 185, notifyJson 207–234, escape 235–274, notifyDtcJson 275–328, queue 329–353 |
| `src/06_GPS.h` | 42 | globals 12–20, `gpsRefresh` 23–41 |
| `src/sdkconfig.h` | 10 | include framework + nimble ext-advertising overrides |
| `c2_firmware.ino` | 75 | includes 3–9, `setup()` 11–22, `loop()` 24–75 (poll 100 ms, BLE 100 ms, debug 1 s) |
| `sdkconfig.defaults` / `sdkconfig.esp32-c2-devkitm-1` | — | sdkconfig preset ของ PlatformIO (ไม่ได้นำมาคำนวณเลขบรรทัด) |

### Top-level workspace (listing only — protected/asset content not read)

- `APP/` — Flutter app `S-GAUGE_Connect_v1.0.20_BLE_C2/`, Web BLE PWA `S-GAUGE_Web_BLE_v0.1.0/`, บิลด์ YAML และ zip/evidence ของ app ย้อนหลัง
- `REF_K_GAUGE_DUO/` — protected reference (read-only, ไม่แก้ไข/ไม่เปิดเนื้อหา)
- `REF_SHOWCASE_MOTO_ECU/` — protected reference (read-only, ไม่แก้ไข/ไม่เปิดเนื้อหา)
- `SUN_DIAG_CYD_DISPLAY/` — V1 legacy frozen (`beta001`)
- `SUN_DIAG_CYD_DISPLAY_V2/` — **active display** (v3.3.0-web-ota)
- `SUN_DIAG_CYD_DISPLAY_V2_TEST/` — test sandbox
- `SUN_DIAG_GAUGE_C2_BLE/` — main transmitter (ESP32-C2), มีโฟลเดอร์ `โค๊ดใช้เป็นต้นแบบห้ามแก้ไข/` ที่อ่าน-only
- `upload_final.log`, `AGENTS.md`, `.gitignore`, `PROJECT_MAP.md` — root docs/artifacts
```