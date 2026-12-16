# SUN DIAG CYD DISPLAY V3 — v3.2.0-stable

> เอกสารภาษาไทย/English สำหรับโปรเจกต์ `SUN_DIAG_CYD_DISPLAY_V3`  
> Bilingual Thai/English reference for `SUN_DIAG_CYD_DISPLAY_V3`.

Release: **`v3.2.0-stable`**  
Commit: sync commit (hash in root `../PROJECT_MAP.md`)
Repository: `Artid1994/SUN_DIAG_CYD_DISPLAY_V3` (`main`)

---

## 1. Project Overview / ภาพรวมโปรเจกต์

**ไทย:** จอแสดงข้อมูล BLE client สำหรับรถ Honda ที่เชื่อมต่อกับ transmitter `SUN-DIAG-C2-BLE` ผ่าน Bluetooth GATT อ่านข้อมูลแบบเรียลไทม์ (read-only) จอ ESP32-2432S028 รูปแบบ CYD 2.8" ใช้ ILI9341 ขนาด 320×240 และ LVGL 8.x หน้าจอใช้ธีม stealth-black สีน้ำเงินเข้มพร้อมสี crimson/accents สีสดเพื่อให้อ่านง่ายหน้าจอเล็ก

**English:** A BLE client display for Honda vehicles connected to `SUN-DIAG-C2-BLE` over Bluetooth GATT in read-only/telemetry mode. It runs on an ESP32-2432S028 CYD 2.8" board with an ILI9341 320×240 LCD and LVGL 8.x. The visual style is stealth-black with crimson/accent highlights for readability on a small screen.

The firmware is a **display/dashboard client**, not the ECU/K-Line transmitter. It receives JSON telemetry from the C2, validates/display values, shows DTC data, records GPS/drag data, and provides settings with safety guards. Dual-slot Wi-Fi Web OTA is enabled (`partitions_ota.csv`, `SG_ENABLE_OTA_PARTITION 1`) with a pre-update slot-size check and a 0.8 s IO35 exit guard; USB upload also syncs `ota_0` + `ota_1` via `scripts/post_upload_ota1.py`.

Internal firmware string is `ui-v3.0.0` (`SG_FIRMWARE_VERSION`), while the release milestone is `v3.2.0-stable`. This is intentional: `ui-v3.0.0` is the UI profile version embedded in the old banner/config; `v3.2.0-stable` is the repository/release tag for the current cleanup/P0 safety milestone.

---

## 2. Version / ฉบับที่

| Item | Value |
|---|---|
| Release tag | `v3.2.0-stable` |
| Commit | sync commit (hash in root `../PROJECT_MAP.md`) |
| Internal UI version | `ui-v3.0.0` (`SG_FIRMWARE_VERSION`, `SG_UI_VERSION_ID`) |
| Build label | `SUN-DIAG-CYD-ui-v3.0.0` |
| DB profile | `HONDA-KLINE-PROFILE-DB` |
| Build mode default | `SG_BUILD_MODE_DEVELOPER` (debug/raw logs enabled unless overridden) |
| OTA partition policy | `partitions_ota.csv`; `SG_ENABLE_OTA_PARTITION 1` (dual-slot AP OTA + boot-slot lock) |
| OTA slots | `ota_0`/`ota_1` = `0x1F0000` (2,031,616 B) each; USB upload mirrors `firmware.bin` into both |

**ไทย:** เบรนท์ปัจจุบันคือ `v3.2.0-stable` (sync commit; hash อยู่ใน root `../PROJECT_MAP.md`) ส่วนสตริงในแฟนไยน์คือ `ui-v3.0.0` ใช้เป็น UI profile version; ไม่ต้องสับสนกับ release tag
**English:** The release is `v3.2.0-stable` (sync commit; hash in root `../PROJECT_MAP.md`); the firmware banner still reports `ui-v3.0.0` as the internal UI profile version.

---

## 3. Hardware & Pinout / ฮาร์ดแวร์และขา

**ไทย:** บอร์ด ESP32-2432S028 (CYD 2.8", ILI9341 320×240, 4 MB Flash). ใช้ SPI สำหรับจอ, PWM สำหรับ backlight, ADC สำหรับ LDR, และ Digital IO35 สำหรับปุ่ม TTP223 (active HIGH). Touchscreen XPT2046 ถูกปิดใช้ถาวรในการ build นี้ (`SG_TEMP_SCREEN_TOUCH_AS_BUTTON 0`) จึงใช้ IO35 เป็นหลัก.

**English:** ESP32-2432S028 CYD 2.8" board with ILI9341 320×240 and 4 MB Flash. The display uses SPI, backlight uses PWM, ambient light uses ADC on GPIO34, and the TTP223 button uses GPIO35 active HIGH. The XPT2046 touchscreen is disabled in this build (`SG_TEMP_SCREEN_TOUCH_AS_BUTTON 0`); IO35 is the primary input.

| Item | Value |
|---|---|
| Board / env | `esp32dev`, ESP32 Dev Module, 240 MHz, 4 MB Flash |
| Display | ILI9341 320×240, SPI, 40 MHz |
| TFT pins | `SCLK=14`, `MOSI=13`, `MISO=12`, `CS=15`, `DC=2`, `RST=-1` |
| Backlight | `GPIO21` (`TFT_BACKLIGHT_PIN`), PWM ch 7, 5 kHz, 8-bit, active HIGH (`SG_BL_ACTIVE_LOW 0`) |
| LDR / ambient light | `GPIO34` (`SG_LIGHT_SENSOR_PIN`), ADC; dark-high raw = 0 |
| Button | `GPIO35` (`BOOT_BUTTON_PIN`), TTP223, active HIGH |
| Touch (disabled) | XPT2046 pins `CS=33`, `SCLK=25`, `MOSI=32`, `MISO=39`, `IRQ=36`; not used in this build |
| Serial | `115200` baud |
| Partition | `platformio.ini` uses `partitions_ota.csv` (`board_build.partitions = partitions_ota.csv`): nvs/otadata, `ota_0` 0x10000/0x1F0000, `ota_1` 0x200000/0x1F0000; each OTA slot is 2,031,616 B |
| Libraries | LVGL 8.x, TFT_eSPI, NimBLE-Arduino 2.x, Preferences, WiFi/WebServer/Update, XPT2046 (compiled but touch disabled) |

**ไทย:** ถ้า LDR อ่านค่าไม่เปลี่ยนเมื่อส่อง/บังแสง ให้ตรวจสอบขั้ว/โพลาริย่อนหวังว่า raw มาก = มืด; ค่า `SG_LIGHT_RAW_DARK_HIGH` อยู่ที่ 0 ใน build นี้  
**English:** If the LDR does not change when covered/illuminated, verify wiring/polarity; `SG_LIGHT_RAW_DARK_HIGH` is `0` here (raw high = bright).

**Note / หมายเหตุ:** `platformio.ini` now sets `board_build.partitions = partitions_ota.csv` and enables `extra_scripts = post:scripts/post_upload_ota1.py`, so a USB upload writes `ota_0` (0x10000) and mirrors the same `firmware.bin` to `ota_1` (0x200000). `SG_ENABLE_OTA_PARTITION 1` enables `17_SG_BootSlot.h` boot-slot locking and the Web AP path.

---

## 4. BLE Client Specification / สเปก BLE Client

**ไทย:** เชื่อมอุปกรณ์ `SUN-DIAG-C2-BLE` ด้วย NimBLE-Arduino 2.x เป็น BLE client (ไม่แบ่งปัน GATT server) โดยสแกน/เชื่อมตามชื่อหรือ service และ subscribe characteristic ที่ใช้ Notify

**English:** The firmware acts as a NimBLE-Arduino 2.x BLE **client** to `SUN-DIAG-C2-BLE`. It scans/connects by name or service and subscribes to the notify characteristic.

| Item | Value |
|---|---|
| Device name | `SUN-DIAG-C2-BLE` |
| Service | `0xFFF0` (`0000fff0-0000-1000-8000-00805f9b34fb`) |
| Notify characteristic | `0xFFF1` (`0000fff1-0000-1000-8000-00805f9b34fb`) |
| Write/command characteristic | `0xFFF2` (`0000fff2-0000-1000-8000-00805f9b34fb`) |
| Telemetry | JSON lines over Notify, parsed by `sgBleParseJsonLine()` |
| Command path | Write to `0xFFF2`, e.g. DTC read/clear and BLE commands |
| Reconnect | `SG_BLE_RECONNECT_MS` (3000 ms in timings) |
| Freshness | `sgLastGoodFrameMs`; GOOD / UNSTABLE / LOST; stale reset path in `02_SG_BleClient.h` |
| Parser | `02_SG_BleClient.h:131-350` `sgBleParseJsonLine()`; bounded parser, no dynamic JSON heap |

**ไทย:** ส่วนแป๊บค่า JSON ใช้ตัวสแกนแบบมีขีดจำกัด (`sgBleFindField`, `sgBleFindStringArray`) ไม่ใช้ JSON library หน่วยความจำ; disconnect จะล้าง buffer กลาง frame เพื่อไม่ให้ขยะปนผลรางวัน  
**English:** JSON parsing uses bounded field/string-array scanners rather than a dynamic JSON library; disconnect resets the partial line buffer so stale bytes cannot leak into the next connection.

**Key functions / ฟังก์ชันหลัก**
- `sgBleParseJsonLine()` — `02_SG_BleClient.h:131-350`
- `sgBleNotifyCallback()` — `02_SG_BleClient.h:351`
- `sgBleStartScan()` — `02_SG_BleClient.h:431`
- `sgBleConnectAndSubscribe()` — `02_SG_BleClient.h:449`
- `sgBleSendCommand()` — `02_SG_BleClient.h:513`
- `sgBleResetEcuTelemetry()` — `02_SG_BleClient.h:529`
- `sgBleResetAllTelemetry()` — `02_SG_BleClient.h:576`
- `sgBleBeginInternal()` / `sgBleTask()` — `02_SG_BleClient.h:584` / `596`
- `sgBleDisconnect()` — `02_SG_BleClient.h:647`
- `sgBleIsConnected()` / `sgBleOpenConnectWindow()` — `02_SG_BleClient.h:669` / `673`

**ไทย/English:** BLE disconnect resets `lineLen`, `discardLine`, and `lineBuf[0]`; DTC/telemetry reset paths clear stale gauge values. The client does not send K-Line frames.

---

## 5. UI: 5 Primary Pages + AF LOG / หน้าจอหลัก 5 หน้า + AF LOG

**ไทย:** หน้าจอใช้งานหลักมี 5 หน้า: GAUGE, LIVE 18, DTC DIAG, SETTINGS, GPS DRAG. ใน build นี้มีหน้า AF LOG Matrix เป็นหน้าขั้นสูงเพิ่มด้วย (enum มี 6 ค่า: 0–5) เพราะ `SG_PAGE_COUNT = 6` รวมทั้ง AF LOG. `07E_SG_Page5_Drag_V2.h` เป็น stub ว่าง (2 บรรทัด) และ Page 5 จริงอยู่ใน `07_SG_UI_V2_ALL.h`

**English:** The primary UI has five pages: GAUGE, LIVE 18, DTC DIAG, SETTINGS, GPS DRAG. This build also includes an advanced AF LOG matrix page; the page enum has six values (0–5) and `SG_PAGE_COUNT = 6` includes AF LOG. `07E_SG_Page5_Drag_V2.h` is a 2-line stub; the real Page 5 lives in `07_SG_UI_V2_ALL.h`.

The visual language is **stealth-black + crimson/accent**: near-black background, dark carbon cards, crimson/orange warnings, green/cyan normal/status. Coordinates/colors are intentionally not modified by documentation-only work.

### 6-Mode Theme System / ระบบธีม 6 โหมด

**ไทย:** `07_SG_UI_V2_ALL.h` มี `effectiveThemeMode()` (0=AUTO, 1=NIGHT, 2=DAY, 3=RACING, 4=NEON, 5=HRC), `isDayLocked()` และ `paletteChanged()` (hash ของ palette 12 สี) ใช้เป็นจุด rebuild/repaint; การเลือกธีมบันทึกใน NVS `theme` (0–5) และ `16_SG_Language.h` ใช้ `sgThemeMode` เดียวกัน. `DAY` ใช้ high-contrast ตัวอักษร/การ์ด (`0xB91C1C` warning, `0xF4F4F4`/`0xFFFFFF` text ตาม context) บนหน้า 1–5; `HRC` ใช้ dark theme + accent strips บนหน้า 5; `RACING`/อื่น ๆ คงที่ตาม `sgThemeV3` palette. `sgPage1V2/2/3/4/5` เรียก `paletteChanged()` ก่อน repaint ส่วนที่ได้ผล; brightness ใช้ 6 สถานะ 0–5.

| Mode | Meaning | Visual / Notes |
|---:|---|---|
| 0 | AUTO | follows ambient light; `isDayLocked()` gates DAY |
| 1 | NIGHT | low-key dark, readable at night |
| 2 | DAY | high-contrast text/cards for daylight |
| 3 | RACING | race accent/highlight styling |
| 4 | NEON | neon accents |
| 5 | HRC | dark theme + Page 5 accent strips |

**English:** `07_SG_UI_V2_ALL.h` defines `effectiveThemeMode()` (0=AUTO, 1=NIGHT, 2=DAY, 3=RACING, 4=NEON, 5=HRC), `isDayLocked()` and `paletteChanged()` (12-color palette hash) as the rebuild/repaint trigger. The chosen mode is persisted in NVS `theme` (0–5); `16_SG_Language.h` shares `sgThemeMode`. DAY uses high-contrast text/cards (`0xB91C1C` warning, `0xF4F4F4`/`0xFFFFFF` text depending on context) across Pages 1–5; HRC uses the dark theme plus Page 5 accent strips; RACING and others use the existing `sgThemeV3` palette. Page 1–5 call `paletteChanged()` before repainting affected areas; brightness uses six states 0–5.

| # | Page / หน้า | File / ไฟล์ | Features / คุณลักษณะ |
|---:|---|---|---|
| 1 | GAUGE | `07_SG_UI_V2_ALL.h` `sgPage1V2` | 24-seg RPM, 12-LED shift light, GPS speed/sats, AFR bar/value, ECT/EOT, TPS/battery/ignition/injector, TPS calibration modal |
| 2 | LIVE 18 | `07_SG_UI_V2_ALL.h` `sgPage2V2` | 18 numeric cells (RPM, TPS, volts, ECT/IAT, MAP, injector, ignition, AFR, O2, STFT/LTFT, IACV, GPS speed), no-data blanks, AFR/ECT color states |
| 3 | DTC DIAG | `07_SG_UI_V2_ALL.h` `sgPage3V2` | Read/clear DTC, armed/disarmed states, engine-running lock, battery gate, cooldown/timeout feedback, Thai `sg_font_thai_14` formatting, 160-byte UTF-8 lines |
| 4 | SETTINGS | `07_SG_UI_V2_ALL.h` `sgPage4V2` | Display/theme, language, auto DTC, smooth, fuel type, ECT/AFR alerts, page lock, factory reset; unlock/edit/hold actions; NVS save/flush |
| 5 | GPS DRAG | `07_SG_UI_V2_ALL.h` `sgPage5V2` | Top speed/best 60/100/201/trap, top RPM/AFR, GPS/BLE/ECU status bars, drag history in NVS, recording/flush logic |
| 6 (advanced) | AF LOG | `07F_SG_Page6_AfLog_V2.h` | 12 RPM × 8 TPS × 3 modes (AFR/IGN/INJ) = 288 cells, background 10 Hz capture when connected/recording/rpm ≥ 1000, follow/highlight, clear |

### Page 3 — Thai DTC Diagnostics / หน้า 3 — DTC แบบไทย

**ไทย:** `sgPage3V2` ใช้ `&sg_font_thai_14` และ buffer UTF-8 160 byte ต่อบรรทัด (`char list[P3_MAX_LINES * 160 + 1]` และ `formatted[160]`) แสดง 42 บันทึก/25 รหัส Honda `MAIN-SUB` เฉลี่ยจาก `src/23_SG_DTC_Database.h` โดย `sgDtcFormatLine()` รับทั้ง `"UNKNOWN DTC"` และสตริงโค้ด raw จาก C2 แล้วแปลงเป็น `MM-SS [ปัจจุบัน]/[ค้างจำ] sensorTH (faultTH)`; ถ้าไม่พบใน DB จะใช้ `รหัสไม่ทราบชนิด`. ข้อมูลปัจจุบันไม่มีตัดท้ายด้วย `...` และวัดความกว้างสูงสุด 287.1 px < 300 px. สถานะว่าง/BLE แสดงไทย เช่น `ไม่พบรหัสเสียในระบบ`, `เปิดกุญแจ ดับเครื่อง แล้วกดอ่านโค้ด`, `โหมดรับข้อมูล BLE (อ่านอย่างเดียว)`, `กำลังอ่าน/ล้างโค้ด...`, `เครื่องกำลังทำงาน - กันการอ่าน/ล้าง`; safety lock (`rpm > 0`, `clearUsedThisIgnition`, `teardown()`, swipe) คงเดิม

**English:** `sgPage3V2` uses `&sg_font_thai_14` with a 160-byte per-line UTF-8 buffer (`char list[P3_MAX_LINES * 160 + 1]` and `formatted[160]`). It renders 42 entries / 25 unique Honda `MAIN-SUB` DTCs from `src/23_SG_DTC_Database.h`; `sgDtcFormatLine()` accepts both `"UNKNOWN DTC"` and raw C2 code strings and emits `MM-SS [ปัจจุบัน]/[ค้างจำ] sensorTH (faultTH)`, falling back to `รหัสไม่ทราบชนิด`. Current entries have zero `...` truncation and a measured max width of 287.1 px, inside the 300 px label. Empty/BLE states are Thai (`ไม่พบรหัสเสียในระบบ`, `เปิดกุญแจ ดับเครื่อง แล้วกดอ่านโค้ด`, `โหมดรับข้อมูล BLE (อ่านอย่างเดียว)`, etc.). Safety locks (`rpm > 0`, `clearUsedThisIgnition`, `teardown()`, swipe) are unchanged.

### Gestures / ทากดและสไลด์

**ไทย:** IO35 สั้น = เลือก/เปลี่ยนหน้า; ค้าง ~800 ms = action เดียว; ค้าง 2 s = unlock/edit Page 4 (หรือ action Page 5); ค้าง 15 s = factory reset confirm (legacy path). สไลด์กว้าง = สลับหน้า; Page 5 มี overlay/hold action แยก. Page lock จะบล็อกการเปลี่ยนหน้าจาก swipe/save-exit และ `sgSetPage()` ยกเว้น boot/factory-reset internal.

**English:** IO35 short tap selects/advances; ~800 ms hold fires one action; 2 s unlocks/edits Page 4 (or triggers Page 5 action); 15 s is the factory-reset confirm path (legacy). Wide swipe changes page; Page 5 has its own hold overlay/actions. When PAGE LOCK is enabled, swipe/save-exit and `sgSetPage()` transitions are blocked except internal boot/factory-reset paths.

---

## 6. NVS Settings & Safety Rules / การตั้งค่า NVS และกฎความปลอดภัย

**ไทย:** ค่าเก็บใน NVS namespace `sgauge_cfg` ผ่าน Preferences. PAGE LOCK บังคับบล็อกการเปลี่ยนหน้า; FUEL TYPE ใช้ `sgFuelScaledAfr()` ปรับค่า AFR ตามเชื้อเพลิง (95/E20/E85; 91 ใช้ reference น้ำมันแกสโซลีน) ทั้งหน้า 1/2 และ Smart Health; ECT/AFR alert ใช้ค่า settings ร่วมกัน (เริ่ม/ factory default 105 °C / 15.5 / 11.5); AUTO DTC สแกนครั้งเดียวต่อ ignition หลัง ECU เสถียร ~1.5 วิและ rpm = 0

**English:** Settings live in NVS namespace `sgauge_cfg` via Preferences. PAGE LOCK blocks page transitions; FUEL TYPE applies `sgFuelScaledAfr()` to displayed/alerted AFR (95/E20/E85; 91 uses gasoline reference) on Pages 1/2 and Smart Health; ECT/AFR thresholds are unified from settings (default/factory 105 °C / 15.5 / 11.5); AUTO DTC is a one-shot scan after ~1.5 s of stable ECU connection with rpm = 0.

Important safety rules:

| Rule / กฎ | Behavior / พฤติกรรม |
|---|---|
| PAGE LOCK | `sgSetPage()` and `sgRequestPage()` block different pages; boot starts on GAUGE when lock is on; factory reset uses an internal bypass |
| FUEL TYPE / AFR scaling | `sgFuelScaledAfr(sgGauge.afr)` applied when `sgGauge.afr > 0.1`; Pages 1/2 display and thresholds use scaled value |
| ECT/AFR alerts | `25_SG_SmartHealth.h` reads `sgGaugeSettings` with fallbacks 105 / 15.5 / 11.5; `00_SG_Config.h` default is 105; factory reset writes all three |
| AUTO DTC | One-shot per ignition/connection; requires `sgAutoDtcEnabled`, BLE+ECU connected, rpm == 0, DTC not busy, ~1.5 s settle; resets when disconnected |
| DTC read/clear | Clear requires rpm == 0, prior readOk/count > 0, not cleared this ignition, battery ≥ 11.5 V; 8 s busy timeout clears stale lines/counts |
| BLE disconnect | Resets partial JSON line buffer; stale ECU/GPS telemetry reset paths avoid old values |
| Factory reset | Clears NVS and runtime defaults, including gauge alert thresholds; page lock is cleared |
| Theme | 6 modes 0–5 in NVS `theme`; `paletteChanged()` 12-color hash; DAY high-contrast across Pages 1–5 |
| OTA/boot slot | Enabled: `partitions_ota.csv` dual-slot, `SG_ENABLE_OTA_PARTITION 1`; `17_SG_BootSlot.h` locks current slot; `/update` has slot-size guard |

**ไทย:** อย่าล้าง DTC while engine running; clear บล็อกเมื่อ rpm > 0 หรือ battery ต่ำ/ไม่มีข้อมูลการอ่านก่อน  
**English:** Do not clear DTC while the engine is running; clear is blocked when rpm > 0, battery is low, or there is no valid prior read.

---

## 7. Memory Footprint / การใช้หน่วยความจำ

Build result at the theme/OTA sync commit (`v3.2.0-stable`, hash in root `PROJECT_MAP.md`):

| Metric | Value |
|---|---:|
| Flash used | 1,749,599 / 2,031,616 bytes (86.1%) |
| RAM used | 81,848 / 327,680 bytes (25.0%) |
| `firmware.bin` | 1,754,432 bytes |
| `firmware.factory.bin` | 1,819,968 bytes (bootloader/partitions, not OTA payload) |
| OTA slot headroom | 277,184 bytes per `0x1F0000` slot |
| Uploaded binary | 1,754,432 bytes (both `ota_0`/`ota_1` readback identical SHA256) |

**ไทย:** Flash/RAM ตามผล `pio run` หลังทำความสะอาด; ตัวเลขอาจเปลี่ยนเล็กน้อยถ้าแก้โค้ด/ไลบรารี  
**English:** Flash/RAM are from the post-cleanup `pio run`; small changes can shift these numbers.

Build warnings: the build log contains vendored-library/include warnings (`TFT_WIDTH/TFT_HEIGHT`, `TOUCH_CS`, `LV_INDEV_DEF_LONG_PRESS_TIME`); there are no warnings from the project logic changes in this milestone.

---

## 8. Build / Upload / Serial / Commands / การสร้างและอัปโหลด

Run from the project folder:

```bash
cd /home/debian13/Desktop/SUN_DIAG_PROJECT/SUN_DIAG_CYD_DISPLAY_V3

pio run -d . 
pio run -d . -t upload --upload-port /dev/ttyUSB0
pio device monitor -p /dev/ttyUSB0 -c baudrate=115200
```

Equivalent absolute path:

```bash
pio run -d /home/debian13/Desktop/SUN_DIAG_PROJECT/SUN_DIAG_CYD_DISPLAY_V3
pio run -d /home/debian13/Desktop/SUN_DIAG_PROJECT/SUN_DIAG_CYD_DISPLAY_V3 -t upload --upload-port /dev/ttyUSB0
```

**ไทย:** ถ้าอัปโหลดแล้ว serial ว่าง/ไม่มี boot banner ให้ reset ด้านตนเองหรือใช้ `pio device monitor`; อย่าสมมติว่าว่างเปล่าหายไป  
**English:** If serial is silent after upload, reset the board/monitor manually; silence is not proof of a bad boot.

The last verified boot after the OTA/theme sync showed `[BOOT] locked current partition: ota_0`, `[HB] loop ok`, zero panics/reboot loops, and both `ota_0`/`ota_1` readback identical. Two `esp_core_dump_flash: No core dump partition found` logs are expected in this partition layout (no coredump partition, not a panic).

### Dual-Slot Wi-Fi Web OTA / OTA สองสลับ

**ไทย:** `partitions_ota.csv` มี `ota_0` 0x10000/0x1F0000 และ `ota_1` 0x200000/0x1F0000 (2,031,616 B ต่อ slot). `platformio.ini` ใช้ไฟล์นี้และเปิด `extra_scripts`; `scripts/post_upload_ota1.py` เขียน `firmware.bin` ลง `ota_1` หลัง upload ลง `ota_0` ทั้งคู่จึงเหมือนกัน. `10_SG_OTA.h` สร้าง AP `SDG-CYD-OTA`/password `12345678` ที่ `192.168.4.1`, endpoint `/update`, เช็ค `esp_ota_get_next_update_partition(nullptr)` กับ payload size ก่อน `Update.begin()`; hold IO35 0.8s set `otaExitRequested` และ `sgOtaExitMode()` clean exit/reboot. Build ใหม่: Flash 1,749,599/2,031,616 (86.1%), RAM 81,848/327,680 (25.0%), `firmware.bin` 1,754,432; headroom 277,184 B/slot.

**English:** `partitions_ota.csv` defines `ota_0` 0x10000/0x1F0000 and `ota_1` 0x200000/0x1F0000 (2,031,616 B per slot). `platformio.ini` selects this table and enables `extra_scripts`; `scripts/post_upload_ota1.py` writes `firmware.bin` to `ota_1` after the USB write to `ota_0`, so both slots stay identical. `10_SG_OTA.h` creates the `SDG-CYD-OTA` AP (password `12345678`) at `192.168.4.1`, serves `/update`, checks `esp_ota_get_next_update_partition(nullptr)` against the payload size before `Update.begin()`, and uses a 0.8 s IO35 hold / `sgOtaExitMode()` clean exit/reboot. New build: Flash 1,749,599/2,031,616 (86.1%), RAM 81,848/327,680 (25.0%), `firmware.bin` 1,754,432; 277,184 B headroom per slot.

---

## 9. Documentation Map / แผนเอกสาร

- `README.md` — this overview, hardware, BLE, pages, NVS/safety, memory, build commands.
- `PROJECT_MAP.md` — complete tree, file/line table, `07_SG_UI_V2_ALL.h` section/function map, NVS keys, quick-edit recipes.
- Root workspace maps: `../AGENTS.md` and `../PROJECT_MAP.md` include the V3 entry.

Policy note / หมายเหตุด้านความปลอดภัยของเอกสาร: large font/asset arrays (`07B_*`, `07C_*`, `21_SG_FontThai14.cpp`, `22_SG_FontSpeed64.c`) are counted by line/size only; their contents were not read or reproduced.