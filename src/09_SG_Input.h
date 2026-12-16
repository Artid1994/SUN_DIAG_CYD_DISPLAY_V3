#pragma once
#include "16_SG_Language.h"
#include "05_SG_DTC.h"
#include "06_SG_Engine.h"
#include "07_SG_UI_V2_ALL.h"

// Forward declarations for functions defined in other headers
void sgSettingsQueueLastPage(SgPage page);
void sgUiInvalidate();
void sgSettingsSaveUserSettings();
void sgThemeApplyActive(bool day);
void sgBacklightWrite(uint8_t duty);
const char* sgUxFactoryResetDoneText();
/*
  09_SG_Input.h
  อินพุตควบคุม SUN DIAG GAUGE ผ่าน TTP223 ที่ GPIO35 (Active HIGH)

  One Button UX: short tap or one 800 ms hold on all five pages.

  หน้า OTA: แตะสั้น = ออกจาก OTA และกลับหน้า Settings
*/

// ประกาศฟังก์ชันที่นิยามในไฟล์ซึ่ง include ภายหลัง
void sgOtaEnterMode();
void sgOtaExitMode();
bool sgBtApplyMonitorSetting();
void sgUiShowNotice(const char *text, uint16_t durationMs);
void sgUiShowNoticeText(SgTextId id, uint16_t durationMs);
void sgDisplayNextMode();
#if SG_UI_V2_PAGE1
namespace sgPage1V2 {
bool calibrationActive();
void openCalibration();
void closeCalibration();
void handleTap();
}  // namespace sgPage1V2
#endif
namespace sgPage5V2 {
void handleHold();
const char *holdPreview();
}
// Page 6 (AF LOG) ถูก define ใน 07F_SG_Page6_AfLog_V2.h ซึ่ง 07_SG_UI.h include
// หลัง 09_SG_Input.h จึงต้อง declare กันที่นี่เพื่อให้เรียกใช้จาก handler ได้
namespace sgPage6V2 {
inline void onHold08s();
}
const char* sgDisplayModeText();
void sgScreenSetOff(bool off);
void sgSettingsSavePageLock();
bool sgFactoryResetAllSettings();
inline bool sgScreenIsOff();

#if SG_BUTTON_ACTIVE_HIGH
bool sgBtnStable = LOW;        // TTP223 ปกติไม่แตะ = LOW
#else
bool sgBtnStable = HIGH;       // ปุ่มแบบ Active LOW ปกติไม่กด = HIGH
#endif
bool sgBtnPressed = false;
// Public debounced IO35 hold state for UI overlays.
volatile bool sgButtonIsHeld = false;
volatile uint32_t sgButtonPressStartMs = 0;
bool sgBtnReadDone = false;
bool sgBtnClearDone = false;
bool sgBtnBtDone = false;
bool sgBtnOtaDone = false;
bool sgBtnActionLocked = false;
uint32_t sgBtnDownMs = 0;
bool sgBtnLongFired = false;

// BETA15: จำแหล่งสัญญาณของ Press ปัจจุบัน เพื่อให้การปลดล็อกค้างตรวจสอบ
// release ของเซนเซอร์ตัวนั้นจริง (TTP223 ใช้ GPIO35, TOUCH ใช้ raw state)
enum SgBtnPressSource : uint8_t { SG_BTN_SRC_NONE = 0, SG_BTN_SRC_TTP223, SG_BTN_SRC_TOUCH };
SgBtnPressSource sgBtnPressSource = SG_BTN_SRC_NONE;
// BETA15: กดค้างจาก TOUCH ที่ไม่เคยมีพิกัด/แรงกดสมเหตุสมผลเลย = สัญญาณรบกวน
bool sgBtnTouchPressHadSaneSample = false;

// คิวขอบสัญญาณปุ่มแบบ FIFO ป้องกัน Press/Release คนละรอบถูกจับคู่กันเมื่อกดรัว
// ISR ทำเพียงบันทึกระดับและเวลา งาน UI/คำสั่งทั้งหมดทำใน loop เท่านั้น
struct SgButtonEdgeEvent {
  uint32_t timeUs;
  bool pressed;
};
static const uint8_t SG_BUTTON_EDGE_QUEUE_SIZE = 32;
volatile SgButtonEdgeEvent sgBtnEdgeQueue[SG_BUTTON_EDGE_QUEUE_SIZE];
volatile uint8_t sgBtnEdgeHead = 0;
volatile uint8_t sgBtnEdgeTail = 0;
volatile uint32_t sgBtnIrqLastEdgeUs = 0;
volatile uint16_t sgBtnEdgeOverflowCount = 0;
uint32_t sgBtnLastActionMs = 0;
uint32_t sgBtnHoldFeedbackLastMs = 0;
portMUX_TYPE sgBtnMux = portMUX_INITIALIZER_UNLOCKED;

#if SG_TEMP_SCREEN_TOUCH_AS_BUTTON
bool sgTouchRawPressed = false;
bool sgTouchStablePressed = false;
bool sgTouchSpiReady = false;
uint32_t sgTouchLastChangeMs = 0;
uint32_t sgTouchLastSampleMs = 0;
SPIClass sgTouchSpi(VSPI);
static bool sgTouchSanePosition = false;
static bool sgTouchSanePressure = false;
#endif

// กรองการแตะสั้นและสัญญาณสะท้อนจาก TTP223
// ปรับให้ตอบสนองไวขึ้น แต่ยังกรอง noise ของ TTP223
static const uint16_t SG_BUTTON_MIN_TAP_MS = 45;
static const uint16_t SG_BUTTON_DEBOUNCE_MS = 20;
static const uint16_t SG_BUTTON_ACTION_COOLDOWN_MS = 120;

// ป้องกันการกดรัวจนเกิดงานวาดจอ/NVS ต่อเนื่องมากเกินไป
static const uint16_t SG_BUTTON_BURST_WINDOW_MS = 1000;
static const uint8_t  SG_BUTTON_BURST_MAX_ACTIONS = 20;
static const uint16_t SG_BUTTON_BURST_LOCK_MS = 100;
uint32_t sgBtnBurstWindowMs = 0;
uint32_t sgBtnBurstLockUntilMs = 0;
uint8_t sgBtnBurstActions = 0;
static const uint16_t SG_BUTTON_HOLD15_MIN_MS = 1500;
static const uint16_t SG_BUTTON_HOLD2_MIN_MS = 2000;
static const uint16_t SG_BUTTON_HOLD3_MIN_MS = 3000;
static const uint16_t SG_BUTTON_HOLD5_MIN_MS = 5000;
static const uint16_t SG_BUTTON_HOLD10_MIN_MS = 9800;
// Fast single long press: one action fires at 800 ms, tap is anything shorter.
static const uint16_t SG_BUTTON_HOLD_FAST_MS = 800;

// BETA20 Clean UX: ถอด gesture แตะ 5 ครั้งออก เพื่อให้ปุ่มเดียวเสถียร
void sgSetPage(SgPage page);
static void sgPageLockResetSequence() {}

// สถานะแถบแสดงความคืบหน้าการกดค้าง ใช้โดย UI เท่านั้น
bool sgButtonHoldVisualActive = false;
uint16_t sgButtonHoldVisualElapsedMs = 0;
uint16_t sgButtonHoldVisualTargetMs = SG_BUTTON_HOLD15_MIN_MS;

// BETA23: หน้ายืนยันคืนค่าโรงงาน ค่าเริ่มต้นอยู่ที่ยกเลิก
bool sgFactoryResetConfirmActive = false;
bool sgFactoryResetConfirmOk = false;

inline bool sgButtonIsPressedLevel(bool level) {
#if SG_BUTTON_ACTIVE_HIGH
  return level == HIGH;
#else
  return level == LOW;
#endif
}

void sgDtcClearLines() {
  sgDtc.count = sgDtc.currentCount = sgDtc.pastCount = 0;
  for (uint8_t i = 0; i < 12; i++) sgDtc.lines[i][0] = '\0';
}

void sgDtcSetEngineRunningLock(const char *a) {
  sgDtc.readOk = sgDtc.clearOk = sgDtc.busy = false;
  sgDtcClearLines();
  snprintf(sgDtc.status, sizeof(sgDtc.status), "%s LOCKED: ENGINE RUNNING", a);
  sgDtc.lastActionMs = millis();
}



static void sgStartupDtcResetForSetting() {
  sgStartupDtcBootMs = millis();
  sgStartupDtcStableSinceMs = 0;
  sgStartupDtcFoundCode = false;
  sgStartupDtcState = sgAutoDtcEnabled ? SG_STARTUP_DTC_WAIT_ECU : SG_STARTUP_DTC_SKIPPED;
}
void IRAM_ATTR sgButtonEdgeIsr() {
  const bool level = digitalRead(BOOT_BUTTON_PIN);
  const uint32_t nowUs = micros();

  portENTER_CRITICAL_ISR(&sgBtnMux);
  if ((uint32_t)(nowUs - sgBtnIrqLastEdgeUs) >= (uint32_t)SG_BUTTON_DEBOUNCE_MS * 1000UL) {
    sgBtnIrqLastEdgeUs = nowUs;
    const uint8_t nextHead = (uint8_t)((sgBtnEdgeHead + 1U) % SG_BUTTON_EDGE_QUEUE_SIZE);
    if (nextHead != sgBtnEdgeTail) {
      sgBtnEdgeQueue[sgBtnEdgeHead].timeUs = nowUs;
      sgBtnEdgeQueue[sgBtnEdgeHead].pressed = sgButtonIsPressedLevel(level);
      sgBtnEdgeHead = nextHead;
    } else {
      // คิวเต็ม: ทิ้งขอบล่าสุดอย่างปลอดภัย ห้ามคำนวณระยะกดจากข้อมูลไม่ครบ
      sgBtnEdgeOverflowCount = (uint16_t)(sgBtnEdgeOverflowCount + 1U);
    }
  }
  portEXIT_CRITICAL_ISR(&sgBtnMux);
}

static void sgSettingUiReset() {
  sgSettingUiMode = SG_SETTING_VIEW;
  sgSettingItem = SG_SETTING_DISPLAY;
  sgSettingSaveCountdownActive = false;
  sgSettingSaveCountdown = 0;
  sgFactoryResetConfirmActive = false;
  sgFactoryResetConfirmOk = false;
}

// Page 4 uses tap-to-leave until an 800 ms hold enters edit mode.
bool sPage4EditMode = false;

#if SG_UI_V2_PAGE4
namespace sgPage4V2 {
inline void onHold2s() { onLongPress(); }
}
#endif

static bool sgPageLockBypass = false;

static void sgNotifyPageLocked() {
  sgUiShowNotice(sgLanguageThai()
                   ? "หน้าล็อก - กดค้าง 2 วิ เพื่อปลด"
                   : "PAGE LOCKED - HOLD 2s TO UNLOCK",
                 1400);
  sgUiInvalidate();
}

void sgSetPage(SgPage page) {
  if (sgPage == page) return;

  if (sgPageLockEnabled && page != sgPage && !sgPageLockBypass) {
    sgNotifyPageLocked();
    return;
  }

  const SgPage oldPage = sgPage;
  if (oldPage == SG_PAGE_SETTING || page == SG_PAGE_SETTING) {
    Serial.printf("[P4-LOCK] reset reason=PAGE_TRANSITION old=%d new=%d unlocked=%d edit=%d\n",
                  (int)oldPage, (int)page, sgPage4V2::isUnlocked() ? 1 : 0,
                  sPage4EditMode ? 1 : 0);
    sgPage4V2::sUnlocked = false;
    sPage4EditMode = false;
  }
  sgPage = page;

  if (page == SG_PAGE_SETTING || page == SG_PAGE_DTC) {
    if (page == SG_PAGE_SETTING) sgSettingUiReset();
    if (page == SG_PAGE_DTC) {
      // เข้าหน้าใหม่: ล้างข้อความผลลัพธ์เก่าออก เพื่อไม่ให้โชว์ "อ่านไม่สำเร็จ" ค้าง
      sgDtc.readOk = sgDtc.clearOk = sgDtc.busy = false;
      sgDtcClearLines();
      sgDtc.status[0] = '\0';
    }
    // หน้า Settings/DTC เป็นการพักโดยตั้งใจ: UI ห้ามแก้สถานะการเชื่อมต่อจริง
    // Engine จะหยุด polling ตาม paused page และ reconnect เมื่อกลับหน้า realtime
    sgReconnectPending = true;
  } else if (oldPage == SG_PAGE_SETTING || oldPage == SG_PAGE_DTC) {
    sgSettingUiReset();
    sgReconnectPending = true;
    sgReconnectNotBeforeMs = millis() + 100;
  }

  sgSettingsQueueLastPage(page);
  sgUiInvalidate();
}

// ตอนตัดสินใจ/รีเซ็ตโรงงานเอง ให้ผ่าน gate ของ PAGE LOCK ได้
static void sgSetPageUnlocked(SgPage page) {
  sgPageLockBypass = true;
  sgSetPage(page);
  sgPageLockBypass = false;
}

void sgInitButton() {
  // GPIO35 เป็นขา Input-only และไม่มี internal pull-up/pull-down
  // ใช้เอาต์พุตดิจิทัลของ TTP223 ขับสัญญาณโดยตรง
  pinMode(BOOT_BUTTON_PIN, INPUT);
#if SG_TEMP_SCREEN_TOUCH_AS_BUTTON
  pinMode(SG_TEMP_TOUCH_IRQ_PIN, INPUT);
  pinMode(SG_TEMP_TOUCH_CS_PIN, OUTPUT);
  digitalWrite(SG_TEMP_TOUCH_CS_PIN, HIGH);
  sgTouchSpi.begin(SG_TEMP_TOUCH_SCLK_PIN, SG_TEMP_TOUCH_MISO_PIN, SG_TEMP_TOUCH_MOSI_PIN, SG_TEMP_TOUCH_CS_PIN);
  sgTouchSpiReady = true;
#endif
  sgBtnStable = digitalRead(BOOT_BUTTON_PIN);
  attachInterrupt(digitalPinToInterrupt(BOOT_BUTTON_PIN), sgButtonEdgeIsr, CHANGE);
}

void sgDtcBlockedByEngine(const char *action) {
  sgDtcSetEngineRunningLock(action);
  sgUiInvalidate();
}

static void sgShowDrivingSafetyLock() {
  sgUiShowNoticeText(SG_TEXT_STOP_ENGINE_FIRST, 2200);
  sgUiInvalidate();
}

// กดสั้นในหน้า 4 ขณะอยู่ในระบบตั้งค่า
static void sgSettingTap() {
#if SG_UI_V2_PAGE4
  // V2 page 4: short tap moves selection highlight down
  sgPage4V2::onTap();
#else
  if (sgFactoryResetConfirmActive) {
    // แตะสั้นสลับ ยกเลิก / ตกลง โดยเปิดหน้ามาค่าเริ่มต้นต้องเป็นยกเลิก
    sgFactoryResetConfirmOk = !sgFactoryResetConfirmOk;
    sgUiInvalidate();
    return;
  }

  if (sgSettingUiMode == SG_SETTING_SELECT) {
    sgSettingItem = (uint8_t)((sgSettingItem + 1) % SG_SETTING_ITEM_COUNT);
  } else if (sgSettingUiMode == SG_SETTING_EDIT) {
    if (sgSettingItem == SG_SETTING_DISPLAY) {
      sgDisplayNextMode();
    } else if (sgSettingItem == SG_SETTING_LANGUAGE) {
      sgLanguage = (sgLanguage == SG_LANG_ENGLISH) ? SG_LANG_THAI : SG_LANG_ENGLISH;
      sgSettingsSaveUserSettings();
    } else if (sgSettingItem == SG_SETTING_AUTO_DTC) {
      sgAutoDtcEnabled = !sgAutoDtcEnabled;
      sgStartupDtcResetForSetting();
      sgSettingsSaveUserSettings();
    } else if (sgSettingItem == SG_SETTING_SMOOTH) {
      sgSmoothLevel = (uint8_t)((sgSmoothLevel + 1U) % SG_SMOOTH_COUNT);
      sgSettingsSaveUserSettings();
    } else if (sgSettingItem == SG_SETTING_FUEL_TYPE) {
      sgFuelType = (uint8_t)((sgFuelType + 1U) % SG_FUEL_COUNT);
      sgSettingsSaveUserSettings();
    } else if (sgSettingItem == SG_SETTING_ACCENT_COLOR) {
      sgAccentTheme = (uint8_t)((sgAccentTheme + 1U) % SG_ACCENT_COUNT);
      sgSettingsSaveUserSettings();
    } else if (sgSettingItem == SG_SETTING_ECT_ALERT) {
      uint16_t v = sgGaugeSettings.ectAlertTempC;
      if (v < 80 || v > 130) v = 105;
      else {
        v += 5;
        if (v > 130) v = 80;
      }
      sgGaugeSettings.ectAlertTempC = v;
      sgSettingsSaveUserSettings();
    } else if (sgSettingItem == SG_SETTING_AFR_ALERT) {
      float lean = sgGaugeSettings.afrLeanAlertThres;
      float rich = sgGaugeSettings.afrRichAlertThres;
      if (lean < 12.0f || lean > 18.0f || rich < 9.0f || rich > 14.0f) {
        lean = 15.5f; rich = 11.5f;
      } else if (lean >= 16.0f) {
        lean = 14.7f; rich = 12.5f;
      } else if (lean >= 15.5f) {
        lean = 15.0f; rich = 12.0f;
      } else {
        lean = 16.0f; rich = 11.0f;
      }
      sgGaugeSettings.afrLeanAlertThres = lean;
      sgGaugeSettings.afrRichAlertThres = rich;
      sgSettingsSaveUserSettings();
    }
  }
  sgUiInvalidate();
#endif
}

// กดค้าง 1.5 วินาทีแล้วปล่อยในหน้า 4: ตั้งค่า / เลือก / ตกลง
static void sgSettingHold15() {
#if SG_UI_V2_PAGE4
  // V2 page 4 handles long press via LVGL event callbacks
  return;
#else
  if (sgFactoryResetConfirmActive) {
    if (!sgFactoryResetConfirmOk) {
      // ยกเลิก: กลับรายการ Settings โดยไม่เปลี่ยนค่า
      sgFactoryResetConfirmActive = false;
      sgFactoryResetConfirmOk = false;
      sgSettingUiMode = SG_SETTING_SELECT;
      sgUiInvalidate();
      return;
    }

    // ตกลง: ล้างเฉพาะ NVS ของ SUN DIAG GAUGE และใช้ค่า Default ทันทีโดยไม่รีบูต
    const bool resetOk = sgFactoryResetAllSettings();
    if (!resetOk) {
      sgFactoryResetConfirmActive = false;
      sgFactoryResetConfirmOk = false;
      sgSettingUiMode = SG_SETTING_SELECT;
      sgUiShowNotice(sgLanguageThai() ? "คืนค่าไม่สำเร็จ" : "RESET FAILED", 2200);
      sgUiInvalidate();
      return;
    }

    // คืน runtime state ให้ตรงกับ Default ที่เพิ่งโหลด
    sgFactoryResetConfirmActive = false;
    sgFactoryResetConfirmOk = false;
    sgSettingUiMode = SG_SETTING_VIEW;
    sgSettingItem = SG_SETTING_DISPLAY;
    sgStartupDtcResetForSetting();
    sgScreenSetOff(false);
    sgThemeApplyActive(false);
    sgBacklightWrite(SG_BL_HIGH_DUTY);
    sgSetPageUnlocked(SG_PAGE_GAUGE);
    sgUiShowNotice(sgUxFactoryResetDoneText(), 2200);
    sgUiInvalidate();
    return;
  }

  if (sgSettingUiMode == SG_SETTING_VIEW) {
    sgSettingUiMode = SG_SETTING_SELECT;
    sgSettingItem = SG_SETTING_DISPLAY;
  } else if (sgSettingUiMode == SG_SETTING_SELECT) {
    if (sgSettingItem == SG_SETTING_FACTORY_RESET) {
      sgFactoryResetConfirmActive = true;
      sgFactoryResetConfirmOk = false; // ค่าเริ่มต้น = ยกเลิก
    } else {
      sgSettingUiMode = SG_SETTING_EDIT;
    }
  } else {
    sgSettingsSaveUserSettings();
    sgSettingUiMode = SG_SETTING_SELECT;
  }
  sgUiInvalidate();
#endif
}

static bool sgButtonBurstAllow(uint32_t now) {
  if ((int32_t)(now - sgBtnBurstLockUntilMs) < 0) return false;

  if (sgBtnBurstWindowMs == 0 || (uint32_t)(now - sgBtnBurstWindowMs) > SG_BUTTON_BURST_WINDOW_MS) {
    sgBtnBurstWindowMs = now;
    sgBtnBurstActions = 0;
  }

  if (sgBtnBurstActions >= SG_BUTTON_BURST_MAX_ACTIONS) {
    sgBtnBurstLockUntilMs = now + SG_BUTTON_BURST_LOCK_MS;
    sgBtnBurstWindowMs = now;
    sgBtnBurstActions = 0;
    SG_PRINTLN("[BUTTON] rapid press guard active");
    return false;
  }

  sgBtnBurstActions++;
  return true;
}

// ลำดับหน้าใช้งานจริง: Gauge -> Data -> DTC -> Setting -> GPS Drag -> AF LOG
static SgPage sgNextRuntimePage(SgPage current) {
  switch (current) {
    case SG_PAGE_GAUGE: return SG_PAGE_DATA;
    case SG_PAGE_DATA: return SG_PAGE_DTC;
    case SG_PAGE_DTC: return SG_PAGE_SETTING;
    case SG_PAGE_SETTING: return SG_PAGE_SYSTEM;
    case SG_PAGE_SYSTEM: return SG_PAGE_AFLOG;
    case SG_PAGE_AFLOG: return SG_PAGE_GAUGE;
    default: return SG_PAGE_GAUGE;
  }
}

// ---------- Short press (tap) ----------
static void sgHandleButtonTap() {
#if SG_UI_V2_PAGE1
  if (sgPage == SG_PAGE_GAUGE && sgPage1V2::calibrationActive()) {
    sgPage1V2::handleTap();
    sgUiInvalidate();
    return;
  }
#endif

  if (sgPage == SG_PAGE_SETTING && sPage4EditMode) {
#if SG_UI_V2_PAGE4
    sgPage4V2::onTap();
#else
    sgSettingTap();
#endif
    return;
  }

  // Normal mode always follows the fixed five-page loop.
  const SgPage nextPage = sgNextRuntimePage(sgPage);
  if (nextPage == SG_PAGE_DTC) sgDtcActionPage = 0;
  sgSetPage(nextPage);
}

// ---------- Single long press: fires once at 800 ms while still held ----------
static void sgHandleButtonLongPress(uint32_t now) {
  (void)now;
  if (sgScreenIsOff()) {
    sgScreenSetOff(false);
    sgUiInvalidate();
    return;
  }

  if (sgPage == SG_PAGE_SETTING) {
#if SG_UI_V2_PAGE4
    if (!sPage4EditMode) {
      // เข้าโหมดแก้ไขโดยไม่เรียก onTap(): onTap() จะเลื่อน sSelRow (+1) ทำให้
      // การกดค้างครั้งถัดไปกระทำบนแถวผิด (desync) sSelRow ถูกตั้งเป็น 0 แล้ว
      // ใน build()/teardown() ดังนั้นจึงแค่เปิดแฟลกต่อไป
      sPage4EditMode = true;
    } else {
      sgPage4V2::onHold2s();
      // SAVE & EXIT changes page; leave edit mode ready for the next entry.
      if (sgPage != SG_PAGE_SETTING) sPage4EditMode = false;
    }
#else
    sgSettingHold15();
#endif
    return;
  }

  if (sgPage == SG_PAGE_GAUGE) {
#if SG_UI_V2_PAGE1
    if (sgPage1V2::calibrationActive()) sgPage1V2::closeCalibration();
    else sgPage1V2::openCalibration();
    sgUiInvalidate();
#endif
    return;
  }

  if (sgPage == SG_PAGE_DATA) {
    sgBrightnessMode = (uint8_t)((sgBrightnessMode + 1U) % 6U);
    sgSettingsSaveBrightness();
    sgUiInvalidate();
    return;
  }

  if (sgPage == SG_PAGE_DTC) {
    sgPageLockResetSequence();
    const bool canRunDtc = sgDtcCanRead();
    if (canRunDtc) {
      if (!sgDtc.readOk) {
        const bool readOk = sgDtcRead();
        if (readOk && sgDtc.count == 0) {
          sgUiShowNoticeText(SG_TEXT_NO_CODE, 2600);
        }
      } else if (sgDtc.count == 0) {
        sgUiShowNoticeText(SG_TEXT_NO_CODE, 2600);
      } else {
        const bool cleared = sgDtcClear();
        if (cleared) {
          sgUiShowNoticeText(SG_TEXT_DTC_CLEAR_DONE, 2600);
          sgDtc.readOk = false;
        }
      }
    } else if (sgGauge.rpm > 0) {
      sgDtcBlockedByEngine(sgDtc.readOk ? "CLEAR" : "READ");
      sgShowDrivingSafetyLock();
    }
    sgUiInvalidate();
    return;
  }

  if (sgPage == SG_PAGE_SYSTEM) {
    sgPage5V2::handleHold();
    sgUiInvalidate();
    return;
  }

  if (sgPage == SG_PAGE_AFLOG) {
    // 0.8s: สลับโหมด AFR -> IGN -> INJ -> AFR (เหมือนปุ่ม TAB บนหน้า AF LOG)
    sgPage6V2::onHold08s();
    sgUiInvalidate();
    return;
  }
}

// ทำคำสั่งเมื่อปล่อยปุ่ม แยกจากตัวอ่านคิว เพื่อให้ระบายหลายเหตุการณ์ได้ในรอบเดียว
static void sgHandleButtonRelease(uint32_t held, uint32_t actionMs) {
  const bool longAlreadyFired = sgBtnLongFired;
  sgBtnLongFired = false;
  // Clear first so the global overlay disappears before release actions run.
  sgButtonIsHeld = false;
  sgButtonPressStartMs = 0;
  sgBtnPressed = false;
  sgBtnPressSource = SG_BTN_SRC_NONE;
  sgBtnTouchPressHadSaneSample = false;
  sgButtonHoldVisualActive = false;
  sgButtonHoldVisualElapsedMs = 0;

  if (held > 20000UL) {
    sgBtnActionLocked = false;
    SG_PRINTLN("[BUTTON] invalid hold duration discarded");
    return;
  }

  if (sgSettingSaveCountdownActive || sgSettingSaveCountdown != 0) {
    sgSettingSaveCountdownActive = false;
    sgSettingSaveCountdown = 0;
  }

  if (sgButtonStuckFault || sgBtnActionLocked) {
    sgButtonStuckFault = false;
    sgBtnActionLocked = false;
    return;
  }

  if (longAlreadyFired) return;  // action already ran at 800 ms
  if (held < SG_BUTTON_MIN_TAP_MS || held >= SG_BUTTON_HOLD_FAST_MS) return;
  if (!sgButtonBurstAllow(actionMs)) return;
  sgBtnLastActionMs = actionMs;

  if (sgScreenIsOff()) {
    sgScreenSetOff(false);
    sgUiInvalidate();
    return;
  }

  sgHandleButtonTap();
}

static void sgProcessButtonEdge(bool edgePressed, uint32_t edgeUs, SgBtnPressSource src) {
  if (edgePressed) {
    if (sgBtnPressed) return; // ไม่รับ Press ซ้อน

    // BETA15: กัน glitch สั้น ๆ ของ TTP223 ที่ผ่าน ISR debounce แล้วขาหายไปแล้ว
    if (src == SG_BTN_SRC_TTP223 &&
        !sgButtonIsPressedLevel(digitalRead(BOOT_BUTTON_PIN))) {
      return;
    }

    sgBtnStable = SG_BUTTON_ACTIVE_HIGH ? HIGH : LOW;
    sgBtnPressed = true;
    sgBtnLongFired = false;
    if (src == SG_BTN_SRC_TTP223) {
      sgButtonPressStartMs = edgeUs / 1000UL;
      sgButtonIsHeld = true;
    }
    sgBtnPressSource = src;
    sgBtnTouchPressHadSaneSample = false;
    sgBtnActionLocked = false;
    sgButtonStuckFault = false;
    sgBtnDownMs = edgeUs / 1000UL;
    sgBtnReadDone = false;
    sgBtnClearDone = false;
    sgBtnBtDone = false;
    sgBtnOtaDone = false;
    // V2 uses the global hold overlay; legacy footer countdown stays off.
    sgButtonHoldVisualActive = false;
    sgButtonHoldVisualElapsedMs = 0;
    sgBtnHoldFeedbackLastMs = 0;
    sgButtonHoldVisualTargetMs = (sgPage == SG_PAGE_SETTING)
      ? SG_BUTTON_HOLD2_MIN_MS
      : SG_BUTTON_HOLD5_MIN_MS;
    Serial.printf("[P4-LOCK] IO35 press start page=%d unlocked=%d edit=%d\n",
                  (int)sgPage, sgPage4V2::isUnlocked() ? 1 : 0,
                  sPage4EditMode ? 1 : 0);
    return;
  }

  if (!sgBtnPressed) return; // Release ที่ไม่มี Press คู่กัน

  sgBtnStable = SG_BUTTON_ACTIVE_HIGH ? LOW : HIGH;
  const uint32_t downUs = sgBtnDownMs * 1000UL;
  const uint32_t held = (uint32_t)(edgeUs - downUs) / 1000UL;
  sgHandleButtonRelease(held, edgeUs / 1000UL);
}

#if SG_TEMP_SCREEN_TOUCH_AS_BUTTON
static uint16_t sgTouchRead12(uint8_t command) {
  if (!sgTouchSpiReady) return 0;

  sgTouchSpi.beginTransaction(SPISettings(SG_TEMP_TOUCH_SPI_FREQ, MSBFIRST, SPI_MODE0));
  digitalWrite(SG_TEMP_TOUCH_CS_PIN, LOW);
  sgTouchSpi.transfer(command);
  const uint16_t hi = sgTouchSpi.transfer(0x00);
  const uint16_t lo = sgTouchSpi.transfer(0x00);
  digitalWrite(SG_TEMP_TOUCH_CS_PIN, HIGH);
  sgTouchSpi.endTransaction();

  return (uint16_t)(((hi << 8) | lo) >> 3);
}

static bool sgScreenTouchPressed() {
  const bool irqLevel = digitalRead(SG_TEMP_TOUCH_IRQ_PIN);
#if SG_TEMP_TOUCH_ACTIVE_LOW
  const bool irqPressed = irqLevel == LOW;
#else
  const bool irqPressed = irqLevel == HIGH;
#endif

  const uint16_t z1 = sgTouchRead12(0xB1);
  const uint16_t z2 = sgTouchRead12(0xC1);
  const uint16_t x = sgTouchRead12(0xD1);
  const uint16_t y = sgTouchRead12(0x91);
  const int16_t pressure = (int16_t)z1 + 4095 - (int16_t)z2;

  const bool sanePosition = x > 100 && x < 4000 && y > 100 && y < 4000;
  const bool sanePressure = pressure >= SG_TEMP_TOUCH_PRESSURE_MIN && pressure <= SG_TEMP_TOUCH_PRESSURE_MAX;
  sgTouchSanePosition = sanePosition;
  sgTouchSanePressure = sanePressure;
  return irqPressed || (sanePosition && sanePressure);
}

static void sgTempScreenTouchTask(uint32_t now) {
  if ((uint32_t)(now - sgTouchLastSampleMs) < SG_TEMP_TOUCH_SAMPLE_MS) return;
  sgTouchLastSampleMs = now;

  const bool rawPressed = sgScreenTouchPressed();
  if (rawPressed != sgTouchRawPressed) {
    sgTouchRawPressed = rawPressed;
    sgTouchLastChangeMs = now;
  }

  if (rawPressed == sgTouchStablePressed) return;
  if ((uint32_t)(now - sgTouchLastChangeMs) < SG_TEMP_TOUCH_DEBOUNCE_MS) return;

  sgTouchStablePressed = rawPressed;
  if (sgTouchStablePressed && sgTouchSanePosition && sgTouchSanePressure) {
    sgBtnTouchPressHadSaneSample = true;
  }
  sgProcessButtonEdge(sgTouchStablePressed, now * 1000UL, SG_BTN_SRC_TOUCH);
}
#endif

// AUTO DTC: สแกนครั้งเดียวต่อ ignition หลัง ECU เสถียร ~1.5 วิ และ rpm = 0
static bool sAutoDtcScannedThisIgnition = false;
static uint32_t sAutoDtcEcuSinceMs = 0;

static void sgAutoDtcTask() {
  const bool ecuReady = sgBtClientConnected && sgGauge.ecuConnected;
  if (!ecuReady) {
    sAutoDtcScannedThisIgnition = false;
    sAutoDtcEcuSinceMs = 0;
    return;
  }
  if (sAutoDtcEcuSinceMs == 0) sAutoDtcEcuSinceMs = millis();
  if (sgAutoDtcEnabled && !sAutoDtcScannedThisIgnition &&
      sgGauge.rpm == 0 && !sgDtc.busy &&
      (uint32_t)(millis() - sAutoDtcEcuSinceMs) >= 1500UL) {
    sAutoDtcScannedThisIgnition = true;
    sgDtcRead();
  }
}

void sgButtonTask() {
  sgAutoDtcTask();
  const uint32_t now = millis();
  uint16_t overflowCount = 0;
  uint8_t processedEdges = 0;

#if SG_TEMP_SCREEN_TOUCH_AS_BUTTON
  sgTempScreenTouchTask(now);
#endif

  // ระบายคิวทั้งหมดในรอบเดียวก่อน sgUiTask()
  // จำกัดตามขนาดคิวเพื่อไม่ให้ Task อื่นอดทำงาน
  while (processedEdges < SG_BUTTON_EDGE_QUEUE_SIZE) {
    bool edgeAvailable = false;
    bool edgePressed = false;
    uint32_t edgeUs = 0;

    portENTER_CRITICAL(&sgBtnMux);
    if (sgBtnEdgeTail != sgBtnEdgeHead) {
      edgeUs = sgBtnEdgeQueue[sgBtnEdgeTail].timeUs;
      edgePressed = sgBtnEdgeQueue[sgBtnEdgeTail].pressed;
      sgBtnEdgeTail = (uint8_t)((sgBtnEdgeTail + 1U) % SG_BUTTON_EDGE_QUEUE_SIZE);
      edgeAvailable = true;
    }
    if (sgBtnEdgeOverflowCount != 0) {
      overflowCount = (uint16_t)(overflowCount + sgBtnEdgeOverflowCount);
      sgBtnEdgeOverflowCount = 0;
    }
    portEXIT_CRITICAL(&sgBtnMux);

    if (!edgeAvailable) break;
    sgProcessButtonEdge(edgePressed, edgeUs, SG_BTN_SRC_TTP223);
    processedEdges++;
  }

  if (overflowCount != 0) {
    sgButtonIsHeld = false;
    sgButtonPressStartMs = 0;
    sgBtnPressed = false;
    sgBtnPressSource = SG_BTN_SRC_NONE;
    sgButtonHoldVisualActive = false;
    sgBtnActionLocked = true;
    SG_PRINT("[BUTTON] edge queue overflow="); SG_PRINTLN(overflowCount);
  }

  // Single long press: fire once at 800 ms while the button is still held.
  // On locked Page 4 the 800 ms fast press must not clear hold state or enter
  // edit; the 2.0 s unlock path below owns this gesture instead.
  const bool p4LockHold = (sgPage == SG_PAGE_SETTING) && SG_UI_V2_PAGE4 &&
                          !sgPage4V2::isUnlocked();
  const uint32_t heldMs = (uint32_t)(now - sgBtnDownMs);
  if (sgBtnPressed && !sgBtnLongFired && heldMs >= SG_BUTTON_HOLD_FAST_MS &&
      !p4LockHold) {
    sgBtnLongFired = true;
    sgButtonIsHeld = false;          // hide the hold overlay immediately
    sgButtonPressStartMs = 0;
    sgButtonHoldVisualActive = false;
    if (sgButtonBurstAllow(now)) {
      sgBtnLastActionMs = now;
      sgHandleButtonLongPress(now);
    }
  }

  // Locked Page 4: 2.0 s hold unlocks. Mark the long press consumed so the
  // release cannot tap or switch pages.
  if (sgBtnPressed && p4LockHold && !sgBtnLongFired &&
      heldMs >= SG_BUTTON_HOLD2_MIN_MS) {
    Serial.printf("[P4-LOCK] IO35 2000ms trigger page=%d unlocked=%d edit=%d\n",
                  (int)sgPage, sgPage4V2::isUnlocked() ? 1 : 0,
                  sPage4EditMode ? 1 : 0);
    sgPage4V2::unlockByTouch();
    Serial.printf("[P4-LOCK] IO35 2000ms done unlocked=%d edit=%d\n",
                  sgPage4V2::isUnlocked() ? 1 : 0, sPage4EditMode ? 1 : 0);
    sgBtnLongFired = true;
    sgButtonIsHeld = false;
    sgButtonPressStartMs = 0;
    sgButtonHoldVisualActive = false;
    sgButtonHoldVisualElapsedMs = 0;
  }

  // อัปเดตแถบกดค้างจากสถานะล่าสุด หลังระบายคิวแล้ว
  if (sgBtnPressed) {
    const uint32_t held = now - sgBtnDownMs;
    if (held >= SG_BUTTON_STUCK_MS && !sgButtonStuckFault) {
      sgButtonStuckFault = true;
      sgBtnActionLocked = true;
      sgButtonHoldVisualActive = false;
      SG_PRINT("[BUTTON] stuck fault source=");
      SG_PRINTLN((sgBtnPressSource == SG_BTN_SRC_TOUCH) ? "TOUCH" : "TTP223");
#if SG_TEMP_SCREEN_TOUCH_AS_BUTTON
      // BETA15: กดค้างจาก TOUCH ที่ไม่เคยมีพิกัด/แรงกดสมเหตุสมผลเลย = สัญญาณรบกวน
      // ปลดล็อกเท่านั้น ไม่สั่งงานใด ๆ; TTP223 ยังคงรอ release จริงตามกฎโปรเจกต์
      if (sgBtnPressSource == SG_BTN_SRC_TOUCH && !sgBtnTouchPressHadSaneSample) {
        sgButtonIsHeld = false;
        sgButtonPressStartMs = 0;
        sgBtnPressed = false;
        sgBtnPressSource = SG_BTN_SRC_NONE;
        sgBtnTouchPressHadSaneSample = false;
        sgButtonStuckFault = false;
        sgBtnActionLocked = false;
        sgUiShowNotice(sgLanguageThai() ? "สัญญาณสัมผัสรบกวน - ปลดล็อกแล้ว" : "TOUCH NOISE - UNLOCKED", 3000);
        SG_PRINTLN("[BUTTON] stuck source=TOUCH rejected as noise (no sane sample)");
        sgUiInvalidate();
        return;
      }
#endif
      sgUiShowNotice(sgLanguageThai()
          ? (SG_TEMP_SCREEN_TOUCH_AS_BUTTON ? "ปุ่มค้าง - ปล่อยปุ่ม หรือแตะจอ" : "ปุ่มค้าง - กรุณาปล่อยปุ่ม")
          : (SG_TEMP_SCREEN_TOUCH_AS_BUTTON ? "BUTTON STUCK - RELEASE OR TAP SCREEN" : "BUTTON STUCK - RELEASE"),
          3000);
      sgUiInvalidate();
    }

    sgButtonHoldVisualElapsedMs = (uint16_t)(held > 65535UL ? 65535UL : held);
    if (sgPage == SG_PAGE_SETTING) {
      sgButtonHoldVisualTargetMs = held >= SG_BUTTON_HOLD2_MIN_MS
          ? SG_BUTTON_HOLD3_MIN_MS : SG_BUTTON_HOLD2_MIN_MS;
    } else if (sgPage == SG_PAGE_DATA) {
      sgButtonHoldVisualTargetMs = 0;
      sgButtonHoldVisualActive = false;
    } else {
      sgButtonHoldVisualTargetMs = SG_BUTTON_HOLD5_MIN_MS;
    }

    // Feedback ขณะกดแสดงเป็นข้อความนับถอยหลังด้านล่างโดย 07_SG_UI.h
    // ไม่ใช้ Notice กลางจอ เพื่อไม่บังค่าหรือข้อความของแต่ละหน้า

    // BETA15: สำรองกรณี interrupt release หาย ตรวจ release จากเซนเซอร์ต้นเหตุจริง
    bool sourceReleased = false;
    if (sgBtnPressSource == SG_BTN_SRC_TOUCH) {
#if SG_TEMP_SCREEN_TOUCH_AS_BUTTON
      sourceReleased = !sgTouchRawPressed;
#else
      sourceReleased = !sgButtonIsPressedLevel(digitalRead(BOOT_BUTTON_PIN));
#endif
    } else {
      sourceReleased = !sgButtonIsPressedLevel(digitalRead(BOOT_BUTTON_PIN));
    }
    if (sourceReleased && held > SG_BUTTON_DEBOUNCE_MS) {
      sgBtnStable = SG_BUTTON_ACTIVE_HIGH ? LOW : HIGH;
      sgHandleButtonRelease(held, now);
    }
  }
}
