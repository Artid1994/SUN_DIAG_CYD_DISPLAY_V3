#pragma once

// BETA8/BETA9: BLE DISPLAY MODE - Stub สำหรับจอ BLE
// ตัดโค้ด K-Line ออกทั้งหมด
// คงชื่อฟังก์ชันว่างไว้ให้ไฟล์อื่นใน src/ เรียกใช้ได้

// ---- ประกาศฟังก์ชันที่ไฟล์อื่นเรียกใช้ ----
void sgUiInvalidate();                       // สั่งให้ UI รอปริ้นใหม่
bool sgDtcRead();                            // อ่าน DTC (BLE mode: return false ทันที)
void sgV330SetSession(uint32_t session);     // ตั้งค่า session V330 (ไม่ทำอะไรใน BLE)
void sgV330UartWatchdog();                   // Watchdog UART V330 (ไม่ทำอะไรใน BLE)
bool sgReadTable17();                        // อ่าน Table17 (BLE: return false)
bool sgReadTable20();                        // อ่าน Table20 (BLE: return false)
void sgEnsureConnected();                    // ตรวจสอบการเชื่อมต่อ (BLE: ไม่มีผล)
void sgMonitorDataTick();                    // tick ข้อมูล monitor (BLE: ไม่ทำอะไร)
void sgResetPeakHold(void);                  // รีเซ็ต peak hold
void sgUpdatePeakHold(void);                 // อัพเดต peak hold
void sgUpdateConnectionHealth();             // อัพเดตสถานะจากความสดของแพ็กเก็ต BLE

// ---- พารามิเตอร์/ค่าคงที่ (กำหนดค่าไม่สำคัญเพื่อให้คอมไพล์ผ่าน) ----
#ifndef SG_STARTUP_DTC_CHECK_ENABLE
#define SG_STARTUP_DTC_CHECK_ENABLE 0
#endif
#ifndef SG_HEALTH_LOST_MS
#define SG_HEALTH_LOST_MS 30000UL
#endif
#ifndef SG_BLE_STALE_MS
#define SG_BLE_STALE_MS 2000UL
#endif
#ifndef SG_ECU_RESTART_REQUIRED_MS
#define SG_ECU_RESTART_REQUIRED_MS 30000UL
#endif
#ifndef SG_KLINE_GAP_MS
#define SG_KLINE_GAP_MS 100UL
#endif

// ---- implement functions (BLE stub) ----

// sgUiInvalidate() ถูก implement ใน 07_SG_UI.h เพื่อ rebuild หน้าปัจจุบันทันที

// Task สำหรับ DTC startup (BLE: ไม่ทำอะไร)
static void sgStartupDtcTask() {
}

// ตรวจสอบ connection timeout (BLE: ไม่ทำอะไร)
static bool sgConnectionStopIfTimeout(uint32_t now) {
  return false;
}

// อัพเดต connection health จากความสดของแพ็กเก็ต BLE
void sgUpdateConnectionHealth() {
  if (!sgBtClientConnected || !sgGauge.ecuConnected ||
      sgLastGoodFrameMs == 0U) {
    sgConnectionHealth = SG_HEALTH_LOST;
    return;
  }

  const uint32_t age = millis() - sgLastGoodFrameMs;
  if (age > SG_HEALTH_LOST_MS) {
    sgConnectionHealth = SG_HEALTH_LOST;
    sgGauge.ecuConnected = false;
  } else if (age > SG_BLE_STALE_MS) {
    sgConnectionHealth = SG_HEALTH_UNSTABLE;
  } else {
    sgConnectionHealth = SG_HEALTH_GOOD;
  }
}

// โพลล์ Table17/Table20 (BLE: ใช้ Read Table17)
bool sgRunNextRealtimePoll() {
  (void)sgReadTable17();
  return false;
}

// Watchdog UART V330 (BLE: ไม่ทำอะไร)
void sgV330UartWatchdog() {
}

// ตั้งค่า session V330 (BLE: ไม่ทำอะไร)
void sgV330SetSession(uint32_t session) {
  (void)session;
}

// อ่าน Table17 (BLE: ไม่ทำอะไร)
bool sgReadTable17() {
  return false;
}

// อ่าน Table20 (BLE: ไม่ทำอะไร)
bool sgReadTable20() {
  return false;
}

// ตรวจสอบการเชื่อมต่อ (BLE: ไม่ทำอะไร)
void sgEnsureConnected() {
}

// Tick ข้อมูล monitor (BLE: ไม่ทำอะไร)
void sgMonitorDataTick() {
}

// รีเซ็ต peak hold
void sgResetPeakHold(void) {
  sgGauge.peakRpm = 0;
  sgGauge.peakEct = 0;
  sgGauge.minBatt = 99.9f;
}

// อัพเดต peak hold
void sgUpdatePeakHold(void) {
  if (sgGauge.rpm > sgGauge.peakRpm) sgGauge.peakRpm = (uint16_t)sgGauge.rpm;
  if (sgGauge.tempC > sgGauge.peakEct) sgGauge.peakEct = sgGauge.tempC;
  if (sgGauge.batteryV > 0.1f && sgGauge.batteryV < sgGauge.minBatt) {
    sgGauge.minBatt = sgGauge.batteryV;
  }
}

// Task หลักสำหรับ engine (BLE: ไม่ทำอะไร ยกเว้น peak hold)
void sgEngineTask() {
  // Replace K-Line polling with BLE display mode
  sgUpdatePeakHold();
}
