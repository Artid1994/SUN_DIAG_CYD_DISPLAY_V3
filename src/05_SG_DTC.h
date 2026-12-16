#if !defined(SG_DTC_STUB_H)
#define SG_DTC_STUB_H

// BETA8/BETA9: BLE DISPLAY MODE - ผูกกับ C2 ผ่าน GATT 0xFFF2
// ไม่ใช้ K-Line / V330 / DTC engine อะไรเลย
// คง sgDtcRead() และ sgDtcClear() ให้ 07_SG_UI.h เรียกใช้ได้

#include "01_SG_Model.h"
#include "02_SG_BleClient.h"   // sgBleSendCommand() / 0xFFF2

// Cooldown 3 วินาทีหลังอ่าน DTC เพื่อกดอ่านซ้ำได้หลายครั้งต่อ ignition cycle
static uint32_t sDtcReadCooldownUntil = 0;

// Safety timeout: ถ้า C2 ไม่ตอบ DTC_READ/DTC_CLEAR ภายใน 8 วินาที ให้ปล่อย
// sgDtc.busy เพื่อไม่ให้ UI ค้าง "READING DTC..." หรือ lock การอ่านครั้งถัดไป
#ifndef SG_DTC_BUSY_TIMEOUT_MS
#define SG_DTC_BUSY_TIMEOUT_MS 8000UL
#endif

static uint32_t sDtcBusySinceMs = 0;

// ---- ประกาศที่ใช้จาก 07_SG_UI.h ----
void sgUiDtcLoadingPump();

// รีเซ็ตสถานะ DTC ทั้งหมด (ECU OFF / BLE ไม่ต่อเนื่อง)
inline void sgDtcReset() {
  sgDtc.count = 0;
  sgDtc.currentCount = 0;
  sgDtc.pastCount = 0;
  sgDtc.readOk = false;
  sgDtc.clearOk = false;
  sgDtc.busy = false;
  sDtcBusySinceMs = 0;
  sgDtc.clearUsedThisIgnition = false;
  memset(sgDtc.lines, 0, sizeof(sgDtc.lines));
  sgDtc.status[0] = '\0';
  sDtcReadCooldownUntil = 0;
}

inline bool sgDtcCanRead() {
  return sgBtClientConnected && sgGauge.ecuConnected && sgGauge.rpm == 0 && !sgDtc.busy &&
         (int32_t)(millis() - sDtcReadCooldownUntil) >= 0;
}

// เรียกจาก 02 เมื่อ busy เปลี่ยน true -> false ใน response DTC
inline void sgDtcOnResponse() {
  sDtcReadCooldownUntil = millis() + 3000UL;
}

// Safety watchdog: ถ้า busy ค้างไว้เกิน SG_DTC_BUSY_TIMEOUT_MS (ไม่มี reply)
// ให้ปล่อย lock และตั้งสถานะเป็น DTC TIMEOUT เพื่อ UI ไม่ค้าง "READING DTC..."
inline void sgDtcBusyWatchdog() {
  if (!sgDtc.busy) {
    sDtcBusySinceMs = 0;
    return;
  }
  if (sDtcBusySinceMs == 0) sDtcBusySinceMs = millis();  // busy ถูกตั้งจาก packet ใน 02
  if ((uint32_t)(millis() - sDtcBusySinceMs) < SG_DTC_BUSY_TIMEOUT_MS) return;

  sgDtc.busy = false;
  sDtcBusySinceMs = 0;
  sgDtc.readOk = false;
  sgDtc.count = 0;
  sgDtc.currentCount = 0;
  sgDtc.pastCount = 0;
  for (uint8_t i = 0; i < sizeof(sgDtc.lines) / sizeof(sgDtc.lines[0]); ++i) {
    sgDtc.lines[i][0] = '\0';
  }
  strncpy(sgDtc.status, "DTC TIMEOUT", sizeof(sgDtc.status) - 1);
  sgDtc.status[sizeof(sgDtc.status) - 1] = 0;
  sgUiInvalidate();
}

// ---- ตัวแปรสถานะ DTC (struct มาจาก 01_SG_Model.h) ----
// ใช้ sgGauge model: sgGauge.sgDtc

// ---- sgDtcRead(): อ่าน DTC (BLE mode) ----
// - ถ้า engine ไม่หมุน => return false
// - ตั้งค่า sgDtc.status = "BLE DISPLAY MODE", sgDtc.readOk = false, sgDtc.busy = false
bool sgDtcRead();

// ---- sgDtcClear(): ล้าง DTC (BLE mode) ----
// - ตั้งค่า sgDtc.status = "CLEAR OK" (หรือข้อความอื่นตามต้องการ)
// - return true
bool sgDtcClear();

// ---- ประกาศอื่นๆ ที่ 07_SG_UI.h เรียกใช้ (ถ้ามีแล้วให้เหลือไว้) ----
void sgDtcClearLines();          // ประกาศถ้ามีใน 07_SG_UI.h
void sgDtcSetEngineRunningLock(const char* a);
bool sgDtcEngineRunning();
inline bool sgDtcEngineRunning() { return sgGauge.rpm > 0; }
void sgDtcBuildCommand(uint8_t service, uint8_t arg, uint8_t out[5]);
bool sgDtcIsEmptyPair(uint8_t m, uint8_t s);
bool sgDtcCodeAlreadyAdded(uint8_t m, uint8_t s, bool cur);
uint8_t sgDtcParseV330Page(const uint8_t* p, uint8_t n, bool cur);
const char* sgDtcClearSafetyReason();
bool sgDtcVerifyClear(uint16_t waitMs);

// ---- ส่วน implement: สั่ง C2 ผ่าน GATT 0xFFF2 ----
inline bool sgDtcRead() {
  if (!sgDtcCanRead()) {
    return false;
  }
  sgDtc.busy = true;
  sDtcBusySinceMs = millis();
  sgDtc.readOk = false;
  strncpy(sgDtc.status, "READING DTC...", sizeof(sgDtc.status) - 1);
  sgDtc.status[sizeof(sgDtc.status) - 1] = 0;

  if (!sgBleSendCommand("DTC_READ")) {
    sgDtc.busy = false;
    sDtcBusySinceMs = 0;
    strncpy(sgDtc.status, "BLE SEND FAILED", sizeof(sgDtc.status) - 1);
    sgDtc.status[sizeof(sgDtc.status) - 1] = 0;
    return false;
  }
  return true;
}

inline bool sgDtcClear() {
  if (!(sgBtClientConnected && sgGauge.ecuConnected && sgGauge.rpm == 0 && !sgDtc.busy &&
        sgDtc.readOk && sgDtc.count > 0 && !sgDtc.clearUsedThisIgnition &&
        sgGauge.batteryV >= 11.5f)) {
    return false;
  }
  sgDtc.busy = true;
  sDtcBusySinceMs = millis();
  strncpy(sgDtc.status, "CLEARING DTC...", sizeof(sgDtc.status) - 1);
  sgDtc.status[sizeof(sgDtc.status) - 1] = 0;

  if (!sgBleSendCommand("DTC_CLEAR")) {
    sgDtc.busy = false;
    sDtcBusySinceMs = 0;
    strncpy(sgDtc.status, "BLE SEND FAILED", sizeof(sgDtc.status) - 1);
    sgDtc.status[sizeof(sgDtc.status) - 1] = 0;
    return false;
  }
  return true;
}

#endif
