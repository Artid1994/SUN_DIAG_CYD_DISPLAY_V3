#pragma once

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <string>

#include "00_SG_Config.h"
#include "01_SG_Model.h"
#include "12_SG_NVStorage.h"
#include "16_SG_Language.h"   // sgRpmDisplayAlpha / sgAfrDisplayFastAlpha / sgSmoothLevel

void sgUpdateConnectionHealth();  // 06_SG_Engine.h (BLE packet freshness)
void sgUiInvalidate();            // 07_SG_UI.h (rebuild current page)
inline void sgDtcReset();         // 05_SG_DTC.h (clear DTC state + cooldown)
inline void sgDtcOnResponse();    // 05_SG_DTC.h (set 3 s read cooldown)
inline void sgDtcBusyWatchdog();  // 05_SG_DTC.h (clear stuck busy + "DTC TIMEOUT")
inline void sgBleResetEcuTelemetry();  // 02_SG_BleClient.h (ECU OFF / stale)
inline void sgBleResetAllTelemetry();  // 02_SG_BleClient.h (ECU + GPS)

#ifndef SG_BLE_DEVICE_NAME
#define SG_BLE_DEVICE_NAME "SUN-DIAG-C2-BLE"
#endif

#ifndef SG_BLE_SERVICE_UUID
#define SG_BLE_SERVICE_UUID "0000fff0-0000-1000-8000-00805f9b34fb"
#endif

#ifndef SG_BLE_NOTIFY_UUID
#define SG_BLE_NOTIFY_UUID "0000fff1-0000-1000-8000-00805f9b34fb"
#endif

#ifndef SG_BLE_COMMAND_UUID
#define SG_BLE_COMMAND_UUID "0000fff2-0000-1000-8000-00805f9b34fb"
#endif

#ifndef SG_BLE_RECONNECT_MS
#define SG_BLE_RECONNECT_MS 3000UL
#endif

// ============== Global Definitions (ประกาศไว้เป็น extern ใน 00_SG_Config.h) ==============
char sgEcuIdHex[32] = "UNKNOWN";
char sgModelName[64] = "";
static SgProfile sgBleRuntimeProfile = {};
SgProfile *sgProfile = &sgBleRuntimeProfile;

// สถานะสำหรับ 07_SG_UI.h
bool sgBtReady = false;
bool sgBtConnectWindowActive = false;
uint32_t sgBtConnectWindowUntilMs = 0;
uint32_t sgBtIdleOffDueMs = 0;

// รายละเอียดตัวเครื่องที่พบในการสแกนสำหรับ Pair UI
struct SgBleScanEntry {
  char name[32];
  char mac[18];
  int8_t rssi;
};

// ============== ตัวแปรภายใน BLE Client ==============
namespace sgBle {
  NimBLEClient *client = nullptr;
    NimBLEScan *scan = nullptr;
    NimBLEAdvertisedDevice *targetDevice = nullptr;
  static bool stackReady = false;
  static bool scanning = false;
  static bool doConnect = false;
  static bool connected = false;
  static bool subscribed = false;
  static BLERemoteCharacteristic *writeChar = nullptr;
  static bool telemetryResetLatch = false;
  static uint32_t lastRecvMs = 0;
  static uint32_t reconnectDueMs = 0;
  static char lineBuf[320];
  static size_t lineLen = 0;
  static bool discardLine = false;
  static char targetMac[18] = "";       // MAC ที่ bind ไว้/ที่จะเชื่อต่อ
  static bool scanPairMode = false;     // true = สแกนแสดงผล, false = auto-connect บน MAC ที่ bind
  static char scanFilterMac[18] = "";
  static portMUX_TYPE scanMux = portMUX_INITIALIZER_UNLOCKED;
  static SgBleScanEntry scanList[6];
  static uint8_t scanCount = 0;
  static SgBleScanEntry scanSnapshot[6];
  static uint8_t scanSnapshotCount = 0;
}

// Public APIs สำหรับ Pair UI / NVS binding
const SgBleScanEntry *sgBleGetScanList(uint8_t *countOut);
bool sgBleBindDevice(const char *mac, const char *name);
bool sgBleUnbind();
void sgBleStartPairScan();
void sgBleStopPairScan();

// ============== ตัวแยกค่า JSON แบบไม่ใช้ Heap ==============
static bool sgBleFindField(const char *json, const char *key, char *out, size_t outSize) {
  if (!json || !key || !out || outSize == 0) return false;
  char pattern[32];
  snprintf(pattern, sizeof(pattern), "\"%s\"", key);
  const char *p = strstr(json, pattern);
  if (!p) return false;
  p += strlen(pattern);
  while (*p == ' ' || *p == '\t' || *p == ':') p++;
  if (!*p) return false;

  size_t i = 0;
  if (*p == '"') {
    p++;
    while (*p && *p != '"' && i < outSize - 1) {
      out[i++] = *p++;
    }
  } else {
    while (*p && *p != ',' && *p != '}' && *p != '\r' && *p != '\n' && i < outSize - 1) {
      if (*p != ' ' && *p != '\t') out[i++] = *p;
      p++;
    }
  }
  out[i] = '\0';
  return i > 0;
}

// ค้น array ของ string เช่น "c":["A","B"] โดยคืน pointer เข้าไปยัง string เดิม
static bool sgBleFindStringArray(const char *json, const char *key,
                                const char **out, size_t maxOut, size_t &count) {
  if (!json || !key || !out) { count = 0; return false; }
  count = 0;

  char pattern[32];
  snprintf(pattern, sizeof(pattern), "\"%s\"", key);
  const char *p = strstr(json, pattern);
  if (!p) return false;
  p += strlen(pattern);
  while (*p && *p != ':') p++;
  if (!*p) return false;
  p++;
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
  if (*p != '[') return false;
  p++;

  while (*p && *p != ']' && count < maxOut) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ',') p++;
    if (!*p || *p == ']') break;
    if (*p == '"') {
      p++;
      const char *start = p;
      while (*p && *p != '"') p++;
      if (*p != '"') break;
      out[count++] = start;
      p++;
    } else {
      while (*p && *p != ',' && *p != ']') p++;
    }
  }
  return count > 0;
}

static void sgBleParseJsonLine(const char *line) {
  if (!line || !line[0]) return;

  const uint32_t now = millis();

  char dtcValue[8];
  if (sgBleFindField(line, "dtc", dtcValue, sizeof(dtcValue)) && atoi(dtcValue) == 1) {
    const bool wasBusy = sgDtc.busy;
    char tmp[96];
    if (sgBleFindField(line, "busy", tmp, sizeof(tmp))) {
      const bool nowBusy = atoi(tmp) != 0;
      sgDtc.busy = nowBusy;
      if (wasBusy && !nowBusy) sgDtcOnResponse();
    }
    if (sgBleFindField(line, "ok", tmp, sizeof(tmp))) sgDtc.readOk = atoi(tmp) != 0;
    if (sgBleFindField(line, "used", tmp, sizeof(tmp))) sgDtc.clearUsedThisIgnition = atoi(tmp) != 0;
    if (sgBleFindField(line, "cur", tmp, sizeof(tmp))) sgDtc.currentCount = (uint8_t)atoi(tmp);
    if (sgBleFindField(line, "pas", tmp, sizeof(tmp))) sgDtc.pastCount = (uint8_t)atoi(tmp);
    if (sgBleFindField(line, "cnt", tmp, sizeof(tmp))) sgDtc.count = (uint8_t)atoi(tmp);
    sgBleFindField(line, "st", sgDtc.status, sizeof(sgDtc.status));

    const char *arr[5] = {nullptr};
    size_t arrCount = 0;
    if (sgBleFindStringArray(line, "c", arr, 5, arrCount)) {
      for (uint8_t i = 0; i < 12; ++i) sgDtc.lines[i][0] = 0;
      for (size_t i = 0; i < arrCount && i < 5; ++i) {
        size_t n = strlen(arr[i]);
        if (n > sizeof(sgDtc.lines[0]) - 1) n = sizeof(sgDtc.lines[0]) - 1;
        memcpy(sgDtc.lines[i], arr[i], n);
        sgDtc.lines[i][n] = 0;
      }
    }
    sgBle::telemetryResetLatch = false;
    sgUiInvalidate();

    // DTC reply ยังเป็น frame ที่ถูกต้องจาก ECU: อัปเดตความสดให้ health/PAGE 5
    // ไม่ drop ไว้กลางทาง (ก่อนหน้านี้ return ก่อนอัปเดต sgLastGoodFrameMs)
    sgBle::lastRecvMs = now;
    sgLastGoodFrameMs = now;
    sgConnectionHealth = SG_HEALTH_GOOD;
    return;
  }

  char tmp[48];

  // Reset GPS and speed if no BLE packet received for >2 seconds
  if (sgBle::lastRecvMs != 0 && (uint32_t)(now - sgBle::lastRecvMs) > 2000UL) {
    sgGauge.gpsSats = 0;
    sgGauge.speedKmh = 0;
  }

  uint32_t seq = 0;
  if (sgBleFindField(line, "seq", tmp, sizeof(tmp))) {
    seq = strtoul(tmp, nullptr, 10);
  }

  GaugeData *g = &sgGauge;
  if (sgBleFindField(line, "rpm", tmp, sizeof(tmp))) {
    const uint16_t rpm = (uint16_t)atoi(tmp);
    g->rpmRaw = rpm;
    // Smoothing ตามระดับที่ผู้ใช้เลือก; เฟรมแรกเริ่มที่ค่าจริงเพื่อไม่ให้ดีเลย์
    const float alpha = sgRpmDisplayAlpha(sgSmoothLevel);
    if (g->rpmFiltered < 1.0f) g->rpmFiltered = (float)rpm;
    else g->rpmFiltered += ((float)rpm - g->rpmFiltered) * alpha;
    g->rpm = (uint16_t)(g->rpmFiltered + 0.5f);
    if (rpm > g->peakRpm) g->peakRpm = rpm;  // peak ใช้ค่าดิบ ไม่โดน smoothing
  }
  if (sgBleFindField(line, "afr", tmp, sizeof(tmp))) {
    const float afr = atof(tmp);
    g->afrRaw = (uint16_t)(afr * 100.0f + 0.5f);
    g->afrRawDecoded = g->afrRaw;
    if (!g->afrFilterReady && afr > 0.1f) {
      g->afrFiltered = afr;
      g->afrFilterReady = true;
    } else if (g->afrFilterReady) {
      g->afrFiltered += (afr - g->afrFiltered) * sgAfrDisplayFastAlpha();
    }
    g->afr = g->afrFiltered;
  }
  if (sgBleFindField(line, "ect", tmp, sizeof(tmp))) {
    float ect = atof(tmp);
    g->tempC = (int16_t)ect;
    if (ect > 0.0f && (int16_t)ect > g->peakEct) g->peakEct = (int16_t)ect;
  }
  if (sgBleFindField(line, "tps", tmp, sizeof(tmp))) g->tps = atof(tmp);
  if (sgBleFindField(line, "bat", tmp, sizeof(tmp))) {
    float bat = atof(tmp);
    g->batteryV = bat;
    if (bat > 0.1f && (g->minBatt < 0.1f || bat < g->minBatt)) g->minBatt = bat;
  }
  if (sgBleFindField(line, "ign", tmp, sizeof(tmp))) g->ignitionDeg = atof(tmp);
  if (sgBleFindField(line, "inj", tmp, sizeof(tmp))) g->injectorMs = atof(tmp);
  if (sgBleFindField(line, "stft", tmp, sizeof(tmp))) g->stftPct = atof(tmp);
  if (sgBleFindField(line, "ltft", tmp, sizeof(tmp))) {
    g->ltftPct = atof(tmp);
    g->ltftValid = true;
  }

  // GPS/Nav information from BLE JSON (keys "gps" / "sats").
  // The JSON line uses short names; GaugeData keeps speed in speedKmh and
  // satellite count in gpsSats.
  if (sgBleFindField(line, "sats", tmp, sizeof(tmp))) {
    g->gpsSats = (uint8_t)atoi(tmp);
  }
  if (sgBleFindField(line, "gps", tmp, sizeof(tmp))) {
    g->speedKmh = (uint16_t)atof(tmp);
  }

  // ---- ค่ารายละเอียดสำหรับหน้า DATA: อ่านจาก JSON ถ้ามี มิฉะนั้นใช้ค่าสำรองที่ปลอดภัย ----
  if (sgBleFindField(line, "iat", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "iatC", tmp, sizeof(tmp))) {
    g->iatC = (int16_t)atoi(tmp);
  } else {
    g->iatC = 0;
  }
  if (sgBleFindField(line, "iatV", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "iatVolt", tmp, sizeof(tmp))) {
    g->iatVolt = atof(tmp);
  } else {
    float iatV = 0.5f + (float)(g->iatC + 40) * 0.025f; // 40C=2.5V, 120C=4.5V
    if (iatV < 0.5f) iatV = 0.5f;
    if (iatV > 4.5f) iatV = 4.5f;
    g->iatVolt = iatV;
  }
  if (sgBleFindField(line, "map", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "mapKpa", tmp, sizeof(tmp))) {
    g->mapKpa = atof(tmp);
  } else {
    g->mapKpa = 0.0f;
  }
  if (sgBleFindField(line, "mapV", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "mapVolt", tmp, sizeof(tmp))) {
    g->mapVolt = atof(tmp);
  } else {
    float mapV = 0.5f + (g->mapKpa / 100.0f) * 4.0f; // 0kPa=0.5V, 100kPa=4.5V
    if (mapV < 0.5f) mapV = 0.5f;
    if (mapV > 4.5f) mapV = 4.5f;
    g->mapVolt = mapV;
  }
  if (sgBleFindField(line, "iacv", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "iacvPulse", tmp, sizeof(tmp))) {
    g->iacvPulse = (uint16_t)atoi(tmp);
  } else {
    g->iacvPulse = 0;
  }
  if (sgBleFindField(line, "injDuty", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "injectorDutyPct", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "inj_duty", tmp, sizeof(tmp))) {
    g->injectorDutyPct = atof(tmp);
  } else {
    // สูตรเริ่มต้นตามคำอธิบายใน GaugeData: duty = injectorMs * RPM / 1200
    g->injectorDutyPct = (g->rpm > 0U && g->injectorMs > 0.0f)
                             ? (g->injectorMs * (float)g->rpm / 1200.0f)
                             : 0.0f;
  }
  if (sgBleFindField(line, "o2", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "o2Volt", tmp, sizeof(tmp))) {
    g->o2Volt = atof(tmp);
  } else {
    g->o2Volt = (g->afr > 0.1f) ? 0.45f : 0.0f; // ค่ากลาง stoichiometric เมื่อไม่มี sensor voltage
  }
  if (sgBleFindField(line, "tpsV", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "tpsVolt", tmp, sizeof(tmp))) {
    g->tpsVolt = atof(tmp);
  } else {
    g->tpsVolt = 0.5f + (g->tps > 0.0f ? g->tps * 0.045f : 0.0f); // 0.5–5 V ตาม TPS%
    if (g->tpsVolt > 5.0f) g->tpsVolt = 5.0f;
  }
  if (sgBleFindField(line, "ectV", tmp, sizeof(tmp)) ||
      sgBleFindField(line, "ectVolt", tmp, sizeof(tmp))) {
    g->ectVolt = atof(tmp);
  } else {
    float ectV = 0.5f + (float)(g->tempC - 40) * 0.05f; // 40C=0.5V, 120C=4.5V
    if (ectV < 0.0f) ectV = 0.0f;
    if (ectV > 5.0f) ectV = 5.0f;
    g->ectVolt = ectV;
  }

  if (sgBleFindField(line, "ecu", tmp, sizeof(tmp))) {
    strncpy(sgEcuIdHex, tmp, sizeof(sgEcuIdHex) - 1);
    sgEcuIdHex[sizeof(sgEcuIdHex) - 1] = '\0';
    const bool nowConnected = (strcmp(tmp, "ON") == 0);
    if (!nowConnected) {
      // ECU OFF / lost K-Line link: รีเซ็ตค่าเก่าทั้งหน้าและค่า DTC
      sgBleResetEcuTelemetry();
      sgUiInvalidate();
      sgBle::telemetryResetLatch = true;
      // ECU OFF ยังถือว่าเป็น packet ที่รับได้: อัปเดต lastRecvMs เพื่อ GPS/speed
      // คง freshness สำหรับ Page 5 Drag แต่ไม่ยกเลิกการล้างค่า ECU ข้างบน
      sgBle::lastRecvMs = now;
      return;
    }
    g->ecuConnected = true;
  } else if (seq > 0) {
    g->ecuConnected = true;
  }

  if (sgBleFindField(line, "model", tmp, sizeof(tmp))) {
    strncpy(sgModelName, tmp, sizeof(sgModelName) - 1);
    sgModelName[sizeof(sgModelName) - 1] = '\0';
    sgBleRuntimeProfile.uiName = sgModelName;
    sgBleRuntimeProfile.code = sgModelName;
    // เมื่อทราบ model ให้ใช้ชุด validate ของ LEAD125 เพื่อไม่ให้ AFR/BAT/metrics ถูกบล็อก
    if (sgModelName[0] != '\0') sgBleRuntimeProfile.id = SG_PROFILE_LEAD125;
  }

  // เฟรมนี้เป็นเฟรมจริงของทั้ง Table17/Table20 สำหรับโหมด BLE display
  g->t17Ok = true;
  g->t20Ok = true;
  g->afrRawDecoded = g->afrRaw;
  g->lastT17Ms = now;
  g->lastT20Ms = now;

  sgBle::lastRecvMs = now;
  sgLastGoodFrameMs = now;
  sgConnectionHealth = SG_HEALTH_GOOD;
  sgBle::telemetryResetLatch = false;
}

// ============== Callbacks ==============
static void sgBleNotifyCallback(BLERemoteCharacteristic *pChar, uint8_t *pData, size_t length, bool isNotify) {
  (void)pChar;
  (void)isNotify;
  for (size_t i = 0; i < length; ++i) {
    char c = (char)pData[i];
    if (c == '\r') continue;
    if (c == '\n') {
      if (sgBle::discardLine) {
        // ละทั้งเฟรมที่ตัดที่ขาด: ต้องรอ newline จึงจะสั่งให้ lineBuf เริ่มใหม่
        sgBle::lineLen = 0;
        sgBle::discardLine = false;
      } else if (sgBle::lineLen > 0) {
        sgBle::lineBuf[sgBle::lineLen] = '\0';
        sgBleParseJsonLine(sgBle::lineBuf);
        sgBle::lineLen = 0;
      }
    } else if (sgBle::discardLine) {
      continue; // ตัวแบ่ง frame ระหว่างทาง ไม่ต้องเก็บ/parse
    } else if (sgBle::lineLen < sizeof(sgBle::lineBuf) - 1) {
      sgBle::lineBuf[sgBle::lineLen++] = c;
    } else {
      // เกิน 319 byte:  discard ทั้งบรรทัดจนกว่าจะถึง \n เพื่อไม่ให้ tail
      // ของ frame เดิมหลุดมาเป็น JSON frame ใหม่
      sgBle::lineLen = 0;
      sgBle::discardLine = true;
    }
  }
}

class SgBleClientCallbacks : public NimBLEClientCallbacks {
  void onConnect(NimBLEClient *pClient) override {
    (void)pClient;
    sgBle::connected = true;
    sgBtReady = true;
    sgBtClientConnected = true;
    sgBtConnectWindowActive = false;
    sgBtIdleOffDueMs = 0;
    sgGauge.ecuConnected = false;
    sgConnectionHealth = SG_HEALTH_LOST;
    sgLastGoodFrameMs = 0;
    sgBle::telemetryResetLatch = false;
    SG_PRINTLN("[BLE] Connected to %s", sgBle::targetMac[0] ? sgBle::targetMac : "SUN-DIAG-C2-BLE");
  }

  void onDisconnect(NimBLEClient *pClient, int reason) override {
    (void)pClient;
    (void)reason;
    sgBle::connected = false;
    sgBle::subscribed = false;
    sgBle::writeChar = nullptr;
    sgBle::telemetryResetLatch = false;
    sgBtReady = false;
    sgBtClientConnected = false;
    sgGauge.ecuConnected = false;
    sgConnectionHealth = SG_HEALTH_LOST;
    sgLastGoodFrameMs = 0;
    sgBle::reconnectDueMs = millis() + SG_BLE_RECONNECT_MS;
    SG_PRINTLN("[BLE] Disconnected");
  }
};

static void sgBleCopyScanSnapshot() {
  portENTER_CRITICAL(&sgBle::scanMux);
  memcpy(sgBle::scanSnapshot, sgBle::scanList, sizeof(sgBle::scanList));
  sgBle::scanSnapshotCount = sgBle::scanCount;
  portEXIT_CRITICAL(&sgBle::scanMux);
}

const SgBleScanEntry *sgBleGetScanList(uint8_t *countOut) {
  sgBleCopyScanSnapshot();
  if (countOut) *countOut = sgBle::scanSnapshotCount;
  return sgBle::scanSnapshot;
}

static void sgBleAddScanResult(const NimBLEAdvertisedDevice *pDevice) {
  if (!pDevice || !pDevice->haveName()) return;
  const std::string name = pDevice->getName();
  if (name.rfind("SUN-DIAG-", 0) != 0) return;

  const std::string ms = pDevice->getAddress().toString();
  char mac[18];
  snprintf(mac, sizeof(mac), "%s", ms.c_str());

  portENTER_CRITICAL(&sgBle::scanMux);
  bool found = false;
  for (uint8_t i = 0; i < sgBle::scanCount; ++i) {
    if (strcmp(sgBle::scanList[i].mac, mac) == 0) {
      strncpy(sgBle::scanList[i].name, name.c_str(), sizeof(sgBle::scanList[i].name) - 1);
      sgBle::scanList[i].name[sizeof(sgBle::scanList[i].name) - 1] = '\0';
      sgBle::scanList[i].rssi = pDevice->getRSSI();
      found = true;
      break;
    }
  }
  if (!found && sgBle::scanCount < 6) {
    SgBleScanEntry &e = sgBle::scanList[sgBle::scanCount++];
    strncpy(e.name, name.c_str(), sizeof(e.name) - 1);
    e.name[sizeof(e.name) - 1] = '\0';
    strncpy(e.mac, mac, sizeof(e.mac) - 1);
    e.mac[sizeof(e.mac) - 1] = '\0';
    e.rssi = pDevice->getRSSI();
  }
  portEXIT_CRITICAL(&sgBle::scanMux);
}

class SgBleScanCallbacks : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice *pDevice) override {
    if (!pDevice) return;

    if (sgBle::scanPairMode) {
      sgBleAddScanResult(pDevice);
      if (sgBle::scanCount >= 6) {
        if (sgBle::scan) sgBle::scan->stop();
        sgBle::scanning = false;
      }
      return;
    }

    // Auto mode: only the MAC saved in NVS may be connected. Never fall back
    // to a name match when a binding exists.
    if (sgBle::targetMac[0] == '\0') return;
    const std::string ms = pDevice->getAddress().toString();
    char mac[18];
    snprintf(mac, sizeof(mac), "%s", ms.c_str());
    if (strcmp(mac, sgBle::targetMac) != 0) return;

    if (sgBle::targetDevice) *sgBle::targetDevice = *pDevice;
    strncpy(sgBle::targetMac, mac, sizeof(sgBle::targetMac) - 1);
    sgBle::targetMac[sizeof(sgBle::targetMac) - 1] = '\0';
    if (sgBle::scan) sgBle::scan->stop();
    sgBle::scanning = false;
    sgBle::doConnect = true;
  }

  void onScanEnd(const NimBLEScanResults &, int) override {
    sgBle::scanning = false;
  }
};

static SgBleClientCallbacks sgBleClientCb;
static SgBleScanCallbacks sgBleScanCb;

static void sgBleStopScan() {
  if (sgBle::scan && sgBle::scanning) {
    sgBle::scan->stop();
  }
  sgBle::scanning = false;
}

static void sgBleStartScanMode(bool pairMode) {
  if (!sgBle::stackReady) return;
  if (sgBle::scanning) sgBleStopScan();

  if (!sgBle::scan) {
    sgBle::scan = NimBLEDevice::getScan();
    sgBle::scan->setScanCallbacks(&sgBleScanCb, true);
    sgBle::scan->setInterval(160);
    sgBle::scan->setWindow(80);
    sgBle::scan->setActiveScan(true);
  }

  sgBle::scanPairMode = pairMode;
  if (pairMode) {
    sgBle::scanFilterMac[0] = '\0';
    portENTER_CRITICAL(&sgBle::scanMux);
    sgBle::scanCount = 0;
    portEXIT_CRITICAL(&sgBle::scanMux);
  } else {
    if (!sgBle::targetMac[0]) return;
    strncpy(sgBle::scanFilterMac, sgBle::targetMac, sizeof(sgBle::scanFilterMac) - 1);
    sgBle::scanFilterMac[sizeof(sgBle::scanFilterMac) - 1] = '\0';
  }

  if (!sgBle::scan->start(8000)) {
    SG_PRINTLN("[BLE] Scan start failed");
    sgBle::scanning = false;
    return;
  }
  sgBle::scanning = true;
  SG_PRINTLN(pairMode ? "[BLE] Pair scan..." : "[BLE] Auto scan bound MAC...");
}

static bool sgBleConnectAndSubscribe() {
  if (!sgBle::targetDevice && !sgBle::targetMac[0]) return false;
  sgBle::writeChar = nullptr;
  if (!sgBle::client) {
    sgBle::client = NimBLEDevice::createClient();
    sgBle::client->setClientCallbacks(&sgBleClientCb);
  }
  // ใช้ timeout ชัดเจน (3000 ms) แทน connect() เดิมที่รอ portMAX_DELAY
  // เพื่อไม่ให้ main loop ค้างนานเกินและไปให้ Task Watchdog จับ
  sgBle::client->setConnectTimeout(3000);
  bool ok = false;
  if (sgBle::targetDevice) {
    ok = sgBle::client->connect(sgBle::targetDevice, true, false, true);
  } else {
    // Bind ผ่าน MAC โดยตรง: ไม่ต้องรอ advertisement เพื่อเชื่อต่อ
    NimBLEAddress addr(sgBle::targetMac, BLE_ADDR_PUBLIC);
    ok = sgBle::client->connect(addr, true, false, true);
  }
  if (!ok) {
    SG_PRINTLN("[BLE] Connect failed (timeout 3s)");
    return false;
  }
  // เจาะ MTU ได้เฉพาะหลัง connect แล้วเท่านั้น (ก่อนหน้านี้ esp_ble_gatt_set_local_mtu ล้มเหลว)
  NimBLEDevice::setMTU(247);

  NimBLERemoteService *pRemoteService = sgBle::client->getService(NimBLEUUID(SG_BLE_SERVICE_UUID));
  if (!pRemoteService) {
    SG_PRINTLN("[BLE] Service 0xFFF0 not found");
    sgBle::client->disconnect();
    return false;
  }

  NimBLERemoteCharacteristic *pRemoteChar = pRemoteService->getCharacteristic(NimBLEUUID(SG_BLE_NOTIFY_UUID));
  if (!pRemoteChar || !pRemoteChar->canNotify()) {
    SG_PRINTLN("[BLE] Notify char 0xFFF1 not found");
    sgBle::client->disconnect();
    return false;
  }

  if (!pRemoteChar->subscribe(true, sgBleNotifyCallback, true)) {
    SG_PRINTLN("[BLE] Subscribe 0xFFF1 failed");
    sgBle::connected = false;
    sgBle::subscribed = false;
    sgBle::writeChar = nullptr;
    sgBle::lineLen = 0;
    sgBle::discardLine = false;
    if (sgBle::client) sgBle::client->disconnect();
    sgBle::reconnectDueMs = millis() + SG_BLE_RECONNECT_MS;
    return false;
  }

  // คำสั่ง write 0xFFF2 (ใช้สำหรับ DTC_READ / DTC_CLEAR)
  sgBle::writeChar = pRemoteService->getCharacteristic(NimBLEUUID(SG_BLE_COMMAND_UUID));
  if (!sgBle::writeChar ||
      !(sgBle::writeChar->canWrite() || sgBle::writeChar->canWriteNoResponse())) {
    SG_PRINTLN("[BLE] Command char 0xFFF2 not found or not writable");
    sgBle::writeChar = nullptr;
  } else {
    SG_PRINTLN("[BLE] Command char 0xFFF2 ready");
  }

  // subscribe() กำลังเขียน CCCD 0x2902 ให้แล้ว; ไม่ต้องเขียนซ้ำ
  sgBle::subscribed = true;
  sgBle::lineLen = 0;
  sgBle::discardLine = false;
  sgBle::lastRecvMs = millis();
  SG_PRINTLN("[BLE] Subscribed 0xFFF1");
  return true;
}

// ส่งคำสั่งแบบสั้นไปเขียนที่ 0xFFF2 (มี newline ปิดท้าย)
inline bool sgBleSendCommand(const char *cmd) {
  if (!cmd || !sgBtClientConnected || !sgBle::writeChar) return false;
  if (!(sgBle::writeChar->canWrite() || sgBle::writeChar->canWriteNoResponse())) return false;

  char out[96];
  size_t n = strlen(cmd);
  if (n > sizeof(out) - 2) n = sizeof(out) - 2;
  memcpy(out, cmd, n);
  out[n++] = '\n';
  out[n] = 0;

  sgBle::writeChar->writeValue(reinterpret_cast<uint8_t *>(out), n, false);
  return true;
}

// รีเซ็ตค่า ECU ทั้งหมด (ใช้ตอน ECU OFF / telemetry หมดอายุ / disconnect)
inline void sgBleResetEcuTelemetry() {
  GaugeData &g = sgGauge;
  g.rpm = 0;
  g.rpmRaw = 0;
  g.rpmFiltered = 0;
  g.peakRpm = 0;
  g.peakEct = 0;
  g.minBatt = 99.9f;
  g.afr = 0;
  g.afrRaw = 0;
  g.afrRawDecoded = 0;
  g.afrFiltered = 0;
  g.afrFilterReady = false;
  g.tempC = 0;
  g.eotC = 0;
  g.tps = 0;
  g.tpsVolt = 0;
  g.ectVolt = 0;
  g.eotVolt = 0;
  g.iatC = 0;
  g.iatVolt = 0;
  g.mapKpa = 0;
  g.mapVolt = 0;
  g.batteryV = 0;
  g.ignitionDeg = 0;
  g.injectorMs = 0;
  g.injectorDutyPct = 0;
  g.stftPct = 0;
  g.ltftPct = 0;
  g.ltftRaw = 0;
  g.ltftValid = false;
  g.o2Volt = 0;
  g.o2HeaterVolt = 0;
  g.iacvPulse = 0;      // field จริงใน build นี้ (มีแค่ iacvPulse ไม่มี iacvStep)
  g.iacvFlow = 0;
  g.t17Ok = false;
  g.t20Ok = false;
  g.lastT17Ms = 0;
  g.lastT20Ms = 0;
  g.ecuConnected = false;

  strncpy(sgModelName, "SUN DIAG", sizeof(sgModelName) - 1);
  sgModelName[sizeof(sgModelName) - 1] = 0;
  sgDtcReset();
}

// รีเซ็ต ECU + GPS แล้วบังคับให้ UI rebuild ทันที
inline void sgBleResetAllTelemetry() {
  sgBleResetEcuTelemetry();
  sgGauge.speedKmh = 0;
  sgGauge.gpsSats = 0;
  sgUiInvalidate();
}

// ============== Public API ==============
void sgBleBeginInternal() {
  if (sgBle::stackReady) return;
  if (!NimBLEDevice::init("SUN-DIAG-CYD")) {
    SG_PRINTLN("[BLE] NimBLE init failed");
    return;
  }
  if (!sgBle::targetDevice) sgBle::targetDevice = new NimBLEAdvertisedDevice();
  NimBLEDevice::setMTU(247);
  sgBle::stackReady = true;

  // โหลดค่าที่ bind ไว้จาก NVS; ถ้ามีจะสแกนเฉพาะ MAC นั้นเท่านั้น
  sgBleLoadBound();
  if (sgBleBoundValid) {
    strncpy(sgBle::targetMac, sgBleBoundMac, sizeof(sgBle::targetMac) - 1);
    sgBle::targetMac[sizeof(sgBle::targetMac) - 1] = '\0';
    sgBleStartScanMode(false);
  } else {
    sgBle::targetMac[0] = '\0';
    // ยังไม่ bind: ไม่ auto-connect เพื่อไม่ให้กระโดดไปตัวอื่น
    sgBle::scanning = false;
  }
}

void sgBleTask() {
  if (!sgBle::stackReady) return;

  // ปล่อย lock DTC ที่ค้างอยู่ (ไม่มี reply มาจาก C2) ก่อนเสมอ
  sgDtcBusyWatchdog();

  sgUpdateConnectionHealth();

  // disconnect หรือค่าที่ BLE ไม่มาสนใจ >1.5 s: ไม่ปล่อยค่าเก่าให้ UI ค้างอยู่
  const uint32_t nowMs = millis();
  const bool packetStale = sgBle::lastRecvMs != 0 &&
                          (uint32_t)(nowMs - sgBle::lastRecvMs) > 1500UL;
  if ((!sgBtClientConnected || packetStale) && !sgBle::telemetryResetLatch) {
    sgBleResetAllTelemetry();
    sgBle::telemetryResetLatch = true;
  }

  static uint32_t lastRssiMs = 0;
  if (sgBle::client != nullptr && sgBle::client->isConnected()) {
    if (millis() - lastRssiMs >= 1000UL) {
      sgGauge.bleRssi = (int8_t)sgBle::client->getRssi();
      lastRssiMs = millis();
    }
  } else {
    sgGauge.bleRssi = -127;
  }

  if (sgBle::doConnect) {
    sgBle::doConnect = false;
    if (!sgBleConnectAndSubscribe()) {
      sgBle::connected = false;
      sgBle::subscribed = false;
      sgBle::writeChar = nullptr;
      sgBtReady = false;
      sgBtClientConnected = false;
      sgGauge.ecuConnected = false;
      sgConnectionHealth = SG_HEALTH_LOST;
      sgLastGoodFrameMs = 0;
      sgBle::reconnectDueMs = millis() + SG_BLE_RECONNECT_MS;
    }
    return;
  }

  if (!sgBle::connected && !sgBle::scanning) {
    if (sgBle::targetMac[0] &&
        (sgBle::reconnectDueMs == 0 || (int32_t)(millis() - sgBle::reconnectDueMs) >= 0)) {
      sgBle::reconnectDueMs = 0;
      sgBleStartScanMode(false);
    }
  }
}

void sgBleDisconnect() {
  if (sgBle::scan && sgBle::scanning) {
    sgBle::scan->stop();
    sgBle::scanning = false;
  }
  if (sgBle::client && sgBle::connected) {
    sgBle::client->disconnect();
  }
  sgBle::connected = false;
  sgBle::subscribed = false;
  sgBle::writeChar = nullptr;
  sgBtClientConnected = false;
  sgBtReady = false;
  sgGauge.ecuConnected = false;
  sgConnectionHealth = SG_HEALTH_LOST;
  sgLastGoodFrameMs = 0;
  // ตัด frame กลางแพ็กเก็ตทิ้ง เพื่อไม่ให้ขยะจากครั้งก่อนปนผลรางวันถัดไป
  sgBle::lineLen = 0;
  sgBle::discardLine = false;
  sgBle::lineBuf[0] = '\0';
}

bool sgBleIsConnected() {
  return sgBle::connected && sgBle::subscribed;
}

void sgBleOpenConnectWindow() {
  sgBtConnectWindowActive = true;
  sgBtConnectWindowUntilMs = millis() + 120000UL;
  sgBtIdleOffDueMs = 0;
  if (!sgBle::connected && !sgBle::scanning) {
    sgBleStartScanMode(sgBle::targetMac[0] == '\0');
  }
}

// ============== Pair / Bind APIs ==============
void sgBleStartPairScan() {
  if (!sgBle::stackReady) return;
  if (sgBle::connected) sgBleDisconnect();
  sgBle::doConnect = false;
  sgBleStartScanMode(true);
}

void sgBleStopPairScan() {
  sgBleStopScan();
}

bool sgBleBindDevice(const char *mac, const char *name) {
  if (!sgBleSaveBound(mac, name)) return false;
  strncpy(sgBle::targetMac, sgBleBoundMac, sizeof(sgBle::targetMac) - 1);
  sgBle::targetMac[sizeof(sgBle::targetMac) - 1] = '\0';
  sgBle::targetDevice = nullptr;
  sgBle::doConnect = false;
  sgBleDisconnect();
  sgBle::reconnectDueMs = 0;
  // เชื่อต่อ MAC ใหม่ทันที (ไม่ต้องรอ advertisement)
  sgBle::doConnect = true;
  SG_PRINTLN("[BLE] Bound %s (%s)", sgBleBoundMac, sgBleBoundName);
  return true;
}

bool sgBleUnbind() {
  if (!sgBleClearBound()) return false;
  sgBle::targetMac[0] = '\0';
  sgBle::targetDevice = nullptr;
  sgBle::doConnect = false;
  sgBle::reconnectDueMs = 0;
  sgBleDisconnect();
  SG_PRINTLN("[BLE] Unbound");
  return true;
}
