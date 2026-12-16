/* SUN DIAG GAUGE - CYD 2.8" ILI9341 (ESP32 Dev Module)
 * ============================================================
 * โปรเจกต์ใหม่ (PlatformIO) ที่คัดมาหมู่ UI และระบบจากต้นแบบ
 *   - ไม่แก้ไข เพิ่ม หรือลบไฟล์ในต้นแบบ
 *   - ตัดส่วน K-Line (02/03/04/06/22) และ BluetoothSerial SPP (18) ออก
 *   - แทนที่ด้วย BLEClient ใหม่ (src/02_SG_BleClient.h)
 *   - ระบบ: LVGL UI + Boot Animation + ปุ่ม IO35 + Backlight IO34/IO21 + BLE Client
 */

#include <Arduino.h>

// Runs before every normal static initializer: proves app entry/early init even
// if a later global constructor (NimBLE/WebServer) stalls before setup().
static void __attribute__((constructor(101))) sgRomEarlyPreSetup() {
  ets_printf("[ROM-EARLY] pre-setup global\n");
}

// UART0 boot/heartbeat trace: independent of USB-CDC selection in Serial.
static HardwareSerial sgUart0(0);
static struct SgGlobalBootBanner {
  SgGlobalBootBanner() {
    sgUart0.begin(115200);
    sgUart0.println("[BOOT] main global init");
  }
} sgGlobalBootBannerObj;

#include <Preferences.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <esp_system.h>

#include "src/00_SG_Config.h"
#include "src/01_SG_Model.h"
#include "src/01A_SG_VehicleData.h"
#include "src/09_SG_Input.h"
#include "src/11_SG_Backlight.h"
#include "src/12_SG_NVStorage.h"
#include "src/13_SG_Timings.h"
#include "src/15_SG_Watchdog.h"
#include "src/16_SG_Language.h"
#include "src/17_SG_BootSlot.h"
#include "src/25_SG_SmartHealth.h"
#include "src/26_SG_UX_Adjustments.h"
#include "src/07_SG_UI.h"
#include "src/07A_SG_BootAnimation.h"
#include "src/02_SG_BleClient.h"
#include "src/10_SG_OTA.h"        // Wi-Fi AP web OTA + AF LOG portal

// Forward declarations (non-blocking boot API)
// sgUiBootAnimationActive() ถูก define เป็น static inline ใน 00_SG_Config.h แล้ว
static void sgUiBootAnimationTask();
static void sgUiPlayBootAnimation();

// ---------- XPT2046 resistive touchscreen (dedicated VSPI bus) ----------
static const uint8_t TOUCH_CLK_PIN = 25;
static const uint8_t TOUCH_MISO_PIN = 39;
static const uint8_t TOUCH_MOSI_PIN = 32;
static const uint8_t TOUCH_CS_PIN = 33;
static const uint8_t TOUCH_IRQ_PIN = 36;

SPIClass touchSpi(VSPI);
XPT2046_Touchscreen xpt2046(TOUCH_CS_PIN, TOUCH_IRQ_PIN);

static lv_indev_drv_t sgTouchIndevDrv;
static lv_indev_t *sgTouchIndev = nullptr;
volatile bool sgTouchIsHeld = false;
volatile uint32_t sgTouchPressStartMs = 0;
static uint32_t sgTouchLostAtMs = 0;
static bool sgTouchLost = false;
static constexpr uint32_t SG_TOUCH_HOLD_GRACE_MS = 200UL;

static void sgTouchRead(lv_indev_drv_t *, lv_indev_data_t *data) {
  // A brief XPT2046 sample glitch must not restart the Page 4 2.0 s hold.
  // Keep the hold/start state for a short grace period while LVGL sees release.
  const bool panelTouched = xpt2046.tirqTouched() && xpt2046.touched();
  TS_Point p{0, 0, 0};
  bool strong = false;
  if (panelTouched) {
    p = xpt2046.getPoint();
    strong = (p.z >= 260);
  }

  if (!strong) {
    if (sgTouchIsHeld) {
      if (!sgTouchLost) {
        sgTouchLost = true;
        sgTouchLostAtMs = millis();
      }
      if ((uint32_t)(millis() - sgTouchLostAtMs) <= SG_TOUCH_HOLD_GRACE_MS) {
        data->state = LV_INDEV_STATE_RELEASED;
        data->point.x = 0;
        data->point.y = 0;
        return;
      }
      sgTouchIsHeld = false;
      sgTouchPressStartMs = 0;
      sgTouchLost = false;
      Serial.printf("[P4-LOCK] touch hold lost (grace expired) page=%d unlocked=%d edit=%d\n",
                    (int)sgPage, sgPage4V2::isUnlocked() ? 1 : 0,
                    sPage4EditMode ? 1 : 0);
      data->state = LV_INDEV_STATE_RELEASED;
      data->point.x = 0;
      data->point.y = 0;
      return;
    }
    sgTouchLost = false;
    data->state = LV_INDEV_STATE_RELEASED;
    data->point.x = 0;
    data->point.y = 0;
    return;
  }

  if (sgTouchLost) sgTouchLost = false;
  if (!sgTouchIsHeld) {
    sgTouchIsHeld = true;
    sgTouchPressStartMs = millis();
    Serial.printf("[P4-LOCK] touch hold start page=%d unlocked=%d edit=%d\n",
                  (int)sgPage, sgPage4V2::isUnlocked() ? 1 : 0,
                  sPage4EditMode ? 1 : 0);
  }

  data->state = LV_INDEV_STATE_PRESSED;
  data->point.x = constrain(map((int)p.x, 260, 3720, 0, 319), 0, 319);
  data->point.y = constrain(map((int)p.y, 300, 3700, 0, 239), 0, 239);
}

static void sgTouchInputBegin() {
  lv_indev_drv_init(&sgTouchIndevDrv);
  // LVGL 8.4 hardcodes 400 ms in lv_hal_indev.h; enforce the 800 ms hold explicitly.
  sgTouchIndevDrv.long_press_time = 800;
  sgTouchIndevDrv.type = LV_INDEV_TYPE_POINTER;
  sgTouchIndevDrv.read_cb = sgTouchRead;
  sgTouchIndev = lv_indev_drv_register(&sgTouchIndevDrv);
}

// ---------- Backlight: GPIO21 5kHz/8bit PWM + GPIO34 LDR ----------
static void sgApplyBacklight() {
  if (sgScreenOff) {
    sgBacklightWrite(0);
    return;
  }

  uint8_t duty;
  if (sgBrightnessMode >= 1 && sgBrightnessMode <= 5) {
    static const uint8_t kFixedDuty[5] = {45, 95, 150, 205, 255};
    duty = kFixedDuty[sgBrightnessMode - 1];
  } else {
    int raw = analogRead(34);
#if SG_LIGHT_RAW_DARK_HIGH
    raw = 4095 - raw;
#endif
    if (raw < 0) raw = 0;
    if (raw > 4095) raw = 4095;

    static float smoothRaw = 0.0f;
    smoothRaw += ((float)raw - smoothRaw) * 0.15f;

    const float t = constrain(smoothRaw / 4095.0f, 0.0f, 1.0f);
    duty = (uint8_t)constrain(45.0f + t * 210.0f, 45.0f, 255.0f);
  }
  sgBacklightWrite(duty);
}

// ---------- ตัวแปรสถานะการเริ่มระบบ ----------
static bool sgCoreStartedAfterBoot = false;

// ---------- ระบบ BLE Client (BLEClient GATT) ----------
static void sgBleBegin() {
  // เริ่ม BLE stack และตั้งชื่ออุปกรณ์ (client เท่านั้น)
  // sgBleBeginInternal() ใน 02_SG_BleClient.h จัดการ BLEDevice::init + scan เอง
  sgBleBeginInternal();
}

static void sgStartCoreAfterBootTask() {
  if (sgCoreStartedAfterBoot) return;
  sgBleBegin();
  sgWatchdogBegin();
  sgCoreStartedAfterBoot = true;
}

// ---------- ตรวจจับว่าหน้า 1 ได้รอบแรกหรือยัง ----------
static void sgUiTaskEarly();

void setup() {
  ets_printf("[ROM-EARLY] pre-setup\n");
  Serial.begin(DEBUG_BAUD);
  sgUart0.println("[BOOT] setup start");
  Serial.printf("[BOOT] reset_reason=%d\n", (int)esp_reset_reason());
  delay(250);

  // ล็อก boot slot ปัจจุบัน ลดโอกาสกลับไปบูตเฟิร์มแวร์เก่า
  sgBootSlotLockCurrent();

  sgSettingsLoad();
  sgPage5V2::init();
  sgPage6V2::init(); // AF LOG boot reset (empty matrix, AFR, REC ON, FOLLOW ON)
  sgInitButton();
  sgUiBegin();
  touchSpi.begin(TOUCH_CLK_PIN, TOUCH_MISO_PIN, TOUCH_MOSI_PIN, TOUCH_CS_PIN);
  xpt2046.begin(touchSpi);
  xpt2046.setRotation(1);
  sgTouchInputBegin();
  // เริ่ม PWM backlight หลัง tft.init() เพื่อป้องกัน TFT_eSPI ตั้งขา BL ทับ PWM
  sgBacklightBegin();
  sgApplyBacklight();

  // เริ่ม Boot Animation (non-blocking)
  sgUiPlayBootAnimation();

  SG_PRINTLN("========================================");
  SG_PRINTLN("SUN DIAG GAUGE ui-v3.0.0 START");
  SG_PRINT("FW="); SG_PRINTLN(SG_FIRMWARE_VERSION);
  SG_PRINT("DB="); SG_PRINTLN(SG_DB_VERSION);
  SG_PRINT("BUILD="); SG_PRINTLN(SG_BUILD_LABEL);
  SG_PRINT("DISP=ILI9341 320x240");
  SG_PRINT("  SPI SCLK=14 MOSI=13 MISO=12 CS=15 DC=2 RST=-1 BL=21");
  SG_PRINT("  BL_FREQUENCY=40000000");
  SG_PRINT("MODE=READ ONLY / BLECLIENT");
  SG_PRINTLN("========================================");
}

void loop() {
  static uint32_t lastSgHeartbeatMs = 0;
  if (millis() - lastSgHeartbeatMs >= 2000UL) {
    lastSgHeartbeatMs = millis();
    sgUart0.println("[HB] loop ok");
  }

  sgUiBootAnimationTask();

  // Wi-Fi AP OTA mode: dedicated loop (web server poll + LVGL progress paint).
  // BLE/page tasks are skipped on purpose so the radio/heap stay with the AP.
  sgOtaWeb::tick();
  if (otaModeActive()) {
    sgUiTask();
    sgWatchdogReset();
    delay(1);
    return;
  }

  // Backlight: fixed levels apply immediately; AUTO updates ~10 Hz with smoothing.
  static uint8_t lastBlMode = 0xFF;
  static bool lastBlOff = true;
  static uint32_t lastBlAutoMs = 0;
  const uint32_t now = millis();
  if (sgBrightnessMode != lastBlMode || sgScreenOff != lastBlOff) {
    lastBlMode = sgBrightnessMode;
    lastBlOff = sgScreenOff;
    sgApplyBacklight();
  } else if (sgBrightnessMode == 0 && (now - lastBlAutoMs) >= 100UL) {
    lastBlAutoMs = now;
    sgApplyBacklight();
  }

  if (!sgCoreStartedAfterBoot) {
    // หน้า 1 ต้องวางให้ปรากฏก่อนเริ่มระบบ BLE/Watchdog
    sgUiTaskEarly();
    if (!sgUiBootAnimationActive() && sgBoot11Page1FirstFramePending) {
      sgBoot11Page1FirstFramePending = false;
      delay(1);
      return;
    }
    sgStartCoreAfterBootTask();
    if (!sgCoreStartedAfterBoot) {
      delay(1);
      return;
    }
  }

  sgButtonTask();
  sgSettingsTask();      // บันทึกหน้าล่าสุดแบบหน่วง (ลดการเขียน NVS)
  sgBleTask();           // BLE Client: scan/connect/parse (no delay)
  sgPage5V2::backgroundTick(); // track drag/top speed on every active page
  sgPage6V2::backgroundTick(); // AF LOG 10 Hz capture: runs with/without Page 6 built
  sgEngineTask();        // peak hold / สถานะเครื่องยนต์ในโหมด BLE
  sgSmartHealthTask();

  // Serial screen inspector: PAGE <n> / BOUNDS (115200)
  while (Serial.available()) {
    const int c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (sgCydCmdLen) {
        sgCydCmdBuf[sgCydCmdLen] = '\0';
        for (uint8_t i = 0; i < sgCydCmdLen; ++i)
          sgCydCmdBuf[i] = (char)toupper((unsigned char)sgCydCmdBuf[i]);
        sgCydHandleSerialLine(sgCydCmdBuf);
        sgCydCmdLen = 0;
      }
    } else if (sgCydCmdLen < sizeof(sgCydCmdBuf) - 1) {
      sgCydCmdBuf[sgCydCmdLen++] = (char)c;
    }
  }
  sgUiTask();
  // Page 5: เขียน NVS ที่เลื่อนค่า (debounce/retry) จาก loop() นอก lv_timer_handler
  // เพื่อไม่ให้บล็อกวาดจอ/ไทเมอร์; ใช้ธุรกรรมเดียวและไม่เขียนซ้ำทุกเฟรม
  sgPage5V2::flushPending(millis(), sgPage5V2::takeFlushForce());
  sgSettingsFlushTask();      // เขียน NVS ครั้งเดียวหลังผู้ใช้หยุดกด 600 ms

  // ออกหน้า Settings แล้วต้องล้างสถานะล็อก/แสดงสถานะแก้ไขทันที
  if (sgPage != SG_PAGE_SETTING) sgPage4V2::resetForLeave();

  // แปลงคำขอหน้าจอที่ยังไม่เกิดเหตุ (swipe/click) เป็น rebuild หน้าจอภายนอก LVGL callback
  if (sgPendingPage >= 0) {
    const int8_t pending = sgPendingPage;
    sgPendingPage = -1;
    if (pending >= 0) sgSetPage((SgPage)pending);
  }

  sgWatchdogReset();
  delay(1);
}

// ---------- ระบบ UI รอบแรกก่อนเริ่ม Core ----------
static void sgUiTaskEarly() {
  static uint32_t lastUiMs = 0;
  const uint32_t now = millis();
  if ((uint32_t)(now - lastUiMs) < 20) return;
  lastUiMs = now;
  sgUiTask();
}
