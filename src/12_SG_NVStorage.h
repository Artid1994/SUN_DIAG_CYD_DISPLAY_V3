#pragma once
/*
  12_SG_NVStorage.h
  เก็บค่า Setting ลง NVS ของ ESP32
  - Bluetooth Monitor ON/OFF
  - brightness mode
  - display theme (Auto/Night/Day)
  - language (English/Thai)
  - Auto DTC ON/OFF
  - Display Smooth Level
  - Racing UI Accent Color (8 colors)
  - last page
  - page 1 lock ON/OFF
  - WiFi SSID/Password สำหรับ OTA
*/
#include <Preferences.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define SG_NVS_NAMESPACE "sgauge_cfg"  // NVS namespace ต้องยาวไม่เกิน 15 ตัวอักษร

Preferences sgPrefs;

// BLE transmitter binding (MAC + advertised name). บันทึกใน NVS เดียวกับ setting อื่น
char sgBleBoundMac[18] = "";   // "C8:DA:29:BE:B7:C6"
char sgBleBoundName[32] = "";  // "SUN-DIAG-B7C6"
bool sgBleBoundValid = false;  // true เมื่อพบ ble_mac ที่ parse ได้

static bool sgBleParseMac(const char *in, uint8_t out[6]) {
  if (!in || !out) return false;
  uint8_t vals[6] = {0};
  int n = 0;
  const char *p = in;
  while (*p) {
    while (*p == ' ' || *p == '\t' || *p == ':' || *p == '-' || *p == '_') p++;
    if (!*p) break;
    if (!isxdigit((unsigned char)p[0]) || !isxdigit((unsigned char)p[1])) return false;
    char hex[3] = {p[0], p[1], 0};
    vals[n++] = (uint8_t)strtoul(hex, nullptr, 16);
    p += 2;
  }
  if (n != 6) return false;
  for (int i = 0; i < 6; ++i) out[i] = vals[i];
  return true;
}

static void sgBleFormatMac(const uint8_t mac[6], char out[18]) {
  snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

// โหลดค่าที่ bind ไว้ ถ้าไม่มี/ค่าเสีย ให้กลับมาเป็น unbound (ไม่ throw)
bool sgBleLoadBound() {
  sgBleBoundMac[0] = '\0';
  sgBleBoundName[0] = '\0';
  sgBleBoundValid = false;
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, true)) return false;
  String mac = sgPrefs.getString("ble_mac", "");
  String name = sgPrefs.getString("ble_name", "");
  sgPrefs.end();
  if (mac.length() == 0) return false;
  uint8_t b[6];
  if (!sgBleParseMac(mac.c_str(), b)) return false;
  char norm[18];
  sgBleFormatMac(b, norm);
  strncpy(sgBleBoundMac, norm, sizeof(sgBleBoundMac) - 1);
  sgBleBoundMac[sizeof(sgBleBoundMac) - 1] = '\0';
  strncpy(sgBleBoundName, name.c_str(), sizeof(sgBleBoundName) - 1);
  sgBleBoundName[sizeof(sgBleBoundName) - 1] = '\0';
  sgBleBoundValid = true;
  return true;
}

// บันทึกคู่ MAC/name ใหม่และอัปเดตค่าที่ runtime ใช้โดยทันที
bool sgBleSaveBound(const char *mac, const char *name) {
  if (!mac || !name || !name[0]) return false;
  uint8_t b[6];
  if (!sgBleParseMac(mac, b)) return false;
  char norm[18];
  sgBleFormatMac(b, norm);
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return false;
  const bool ok = sgPrefs.putString("ble_mac", norm) > 0 &&
                  sgPrefs.putString("ble_name", name) > 0;
  sgPrefs.end();
  if (!ok) return false;
  strncpy(sgBleBoundMac, norm, sizeof(sgBleBoundMac) - 1);
  sgBleBoundMac[sizeof(sgBleBoundMac) - 1] = '\0';
  strncpy(sgBleBoundName, name, sizeof(sgBleBoundName) - 1);
  sgBleBoundName[sizeof(sgBleBoundName) - 1] = '\0';
  sgBleBoundValid = true;
  return true;
}

bool sgBleClearBound() {
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return false;
  sgPrefs.remove("ble_mac");
  sgPrefs.remove("ble_name");
  sgPrefs.end();
  sgBleBoundMac[0] = '\0';
  sgBleBoundName[0] = '\0';
  sgBleBoundValid = false;
  return true;
}

// ล็อกหน้า Gauge เพื่อป้องกันการแตะเปลี่ยนหน้าโดยไม่ตั้งใจขณะขับขี่
bool sgPageLockEnabled = false;

// 91 RON ใช้ได้แม้ enum fuel เดิมมีแค่ 95/E20/E85
bool sgFuel91 = false;

// App Auth Trusted: ใส่ PIN ถูกครั้งแรกแล้วจำสถานะไว้ใน NVS
bool sgAppAuthTrusted = false;

// บันทึกหน้าล่าสุดแบบหน่วงเวลา เพื่อลดการเขียน NVS เมื่อผู้ใช้กดเปลี่ยนหน้าถี่
bool sgLastPageSavePending = false;
SgPage sgLastPagePending = SG_PAGE_GAUGE;
SgPage sgLastPageSaved = SG_PAGE_GAUGE;
uint32_t sgLastPageSaveDueMs = 0;
static const uint16_t SG_LAST_PAGE_SAVE_DELAY_MS = 1500;

static inline void sgSanitizeGaugeSettingsDefaults() {
  if (sgGaugeSettings.ectAlertTempC < 85 || sgGaugeSettings.ectAlertTempC > 125)
    sgGaugeSettings.ectAlertTempC = 105;
  if (sgGaugeSettings.afrLeanAlertThres < 12.0f || sgGaugeSettings.afrLeanAlertThres > 18.0f)
    sgGaugeSettings.afrLeanAlertThres = 15.5f;
  if (sgGaugeSettings.afrRichAlertThres < 9.0f || sgGaugeSettings.afrRichAlertThres > 14.0f)
    sgGaugeSettings.afrRichAlertThres = 11.5f;
}

void sgSettingsLoad() {
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, true)) {
    // NVS ว่าง/เข้าไม่ได้: ต้องได้ค่าเริ่มต้นที่ใช้ได้ทันที ไม่ให้ค่า 0 หลุดไปใช้
    sgSanitizeGaugeSettingsDefaults();
    return;
  }
  // Beta12: Bluetooth จะเปิดเองหลัง Boot เฉพาะกรณีเคยยืนยัน PIN แล้วเท่านั้น
  // ก่อนอ่านค่า trusted จาก NVS ให้เริ่มจากปิดไว้ก่อน
  sgBtMonitorEnabled = false;

  sgBrightnessMode = sgPrefs.getUChar("bright", sgBrightnessMode);
  if (sgBrightnessMode > SG_BL_MANUAL_LEVEL_MAX) sgBrightnessMode = 0;

  sgThemeMode = sgPrefs.getUChar("theme", 0);
  if (sgThemeMode > 5) sgThemeMode = 0;

  sgLanguage = sgPrefs.getUChar("lang", SG_LANG_THAI);
  if (sgLanguage > SG_LANG_THAI) sgLanguage = SG_LANG_ENGLISH;

  sgPageLockEnabled = sgPrefs.getBool("page_lock", false);

  sgAutoDtcEnabled = sgPrefs.getBool("auto_dtc", true);
  sgSmoothLevel = sgPrefs.getUChar("smooth", SG_SMOOTH_BALANCED);
  if (sgSmoothLevel >= SG_SMOOTH_COUNT) sgSmoothLevel = SG_SMOOTH_BALANCED;

  sgFuelType = sgPrefs.getUChar("fuel", SG_FUEL_95);
  if (sgFuelType >= SG_FUEL_COUNT) sgFuelType = SG_FUEL_95;
  sgFuel91 = sgPrefs.getBool("fuel91", false);

  sgAccentTheme = sgPrefs.getUChar("accent", SG_ACCENT_RED);
  if (sgAccentTheme >= SG_ACCENT_COUNT) sgAccentTheme = SG_ACCENT_RED;

#if SG_APP_AUTH_ENABLE && SG_APP_AUTH_REMEMBER_TRUSTED
  sgAppAuthTrusted = sgPrefs.getBool("app_trust", false);
#else
  sgAppAuthTrusted = false;
#endif

#if SG_BT_MONITOR_ENABLE
  // ถ้าเครื่องนี้เคยยืนยัน PIN แล้ว ให้ sgBtApplyMonitorSetting() เปิดหน้าต่าง reconnect หลัง Boot
  sgBtMonitorEnabled = sgAppAuthTrusted;
#endif

  // คืนหน้าสุดท้ายที่บันทึกไว้ (เขียนแบบหน่วงใน sgSettingsTask) แต่ไม่เริ่มบน
  // หน้าตั้งค่า: หน้านี้อาจถูกล็อก/เป็นหน้าพัก ให้เริ่มบน Gauge แทน
  sgPage = (SgPage)sgPrefs.getUChar("page", (uint8_t)SG_PAGE_GAUGE);
  if (sgPage > SG_PAGE_AFLOG || sgPage == SG_PAGE_SETTING) sgPage = SG_PAGE_GAUGE;
  sgLastPageSaved = sgPage;
  sgLastPagePending = sgPage;
  sgLastPageSavePending = false;
  sgLastPageSaveDueMs = 0;
  sgSanitizeGaugeSettingsDefaults();
  // PAGE LOCK: ตอน boot เริ่มบน Gauge เสมอ เพื่อไม่ให้ตกอยู่ในหน้าที่ล็อกอยู่แล้ว
  if (sgPageLockEnabled) {
    sgPage = SG_PAGE_GAUGE;
    sgLastPageSaved = sgPage;
    sgLastPagePending = sgPage;
    sgLastPageSavePending = false;
    sgLastPageSaveDueMs = 0;
  }
  sgPrefs.end();
}

void sgSettingsSavePageLock() {
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return;
  sgPrefs.putBool("page_lock", sgPageLockEnabled);
  sgPrefs.end();
}

void sgSettingsSaveBluetooth() {
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return;
  // Beta9: ไม่บันทึกให้ Bluetooth เปิดเองหลังรีบูต
  sgPrefs.putBool("bt_mon", false);
  sgPrefs.end();
}

void sgSettingsSaveBrightness() {
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return;
  sgPrefs.putUChar("bright", sgBrightnessMode);
  sgPrefs.end();
}

void sgSettingsSaveLanguage() {
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return;
  sgPrefs.putUChar("theme", sgThemeMode);
  sgPrefs.putUChar("lang", sgLanguage);
  sgPrefs.end();
}

void sgSettingsQueueLastPage(SgPage page) {
  // หน่วงการเขียน: เซียนค่าแล้วให้ sgSettingsTask เขียนครั้งเดียวหลังผู้ใช้
  // เปลี่ยนหน้าสงบแล้ว (1.5 วิ) ไม่ต้องเขียน NVS ทุกครั้งที่สลับหน้า
  if (page <= SG_PAGE_AFLOG) {
    sgLastPagePending = page;
    sgLastPageSavePending = true;
    sgLastPageSaveDueMs = millis() + SG_LAST_PAGE_SAVE_DELAY_MS;
  }
}

void sgSettingsTask() {
  if (!sgLastPageSavePending) return;
  if ((int32_t)(millis() - sgLastPageSaveDueMs) < 0) return;

  if (sgLastPagePending == sgLastPageSaved) {
    sgLastPageSavePending = false;
    return;
  }

  // เขียนครั้งเดียวหลังผู้ใช้หยุดกด ลดโอกาส NVS/จอ/ECU ทำงานหนักพร้อมกัน
  yield();
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) {
    // เขียนไม่สำเร็จ: คงค่า pending ไว้และลองอีกครั้ง (ไม่ล็อก UI)
    sgLastPageSaveDueMs = millis() + 2000UL;
    return;
  }
  if (sgPrefs.putUChar("page", (uint8_t)sgLastPagePending) == 0) {
    sgPrefs.end();
    sgLastPageSaveDueMs = millis() + 2000UL;
    return;  // คง pending ไว้เพื่อไม่ให้การเขียนล้มเหลวเสียข้อมูล
  }
  sgPrefs.end();
  sgLastPageSaved = sgLastPagePending;
  sgLastPageSavePending = false;
  yield();
}

// บันทึกค่าที่ผู้ใช้เปลี่ยนทั้งหมดในครั้งเดียว
void sgSettingsSaveUserSettings() {
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return;
  // Beta9: ไม่บันทึกให้ Bluetooth เปิดเองหลังรีบูต
  sgPrefs.putBool("bt_mon", false);
  sgPrefs.putUChar("bright", sgBrightnessMode);
  sgPrefs.putUChar("theme", sgThemeMode);
  sgPrefs.putUChar("lang", sgLanguage);
  sgPrefs.putBool("auto_dtc", sgAutoDtcEnabled);
  sgPrefs.putUChar("smooth", sgSmoothLevel);
  sgPrefs.putUChar("fuel", sgFuelType);
  sgPrefs.putBool("fuel91", sgFuel91);
  sgPrefs.putUChar("accent", sgAccentTheme);
  sgPrefs.putBool("page_lock", sgPageLockEnabled);
  sgPrefs.end();
}

// Debounced NVS writer: rapid Page 4 taps only mark dirty; the loop writes
// once 600 ms after the last tap. SAVE & EXIT forces an immediate flush.
static bool sgSettingsSavePending = false;
static uint32_t sgSettingsSaveDueMs = 0;
static const uint32_t SG_SETTINGS_SAVE_DELAY_MS = 600;

void sgSettingsQueueSave() {
  sgSettingsSavePending = true;
  sgSettingsSaveDueMs = millis() + SG_SETTINGS_SAVE_DELAY_MS;
}

void sgSettingsFlushTask(bool force = false) {
  if (!force && (!sgSettingsSavePending ||
      (int32_t)(millis() - sgSettingsSaveDueMs) < 0)) return;
  sgSettingsSavePending = false;
  sgSettingsSaveUserSettings();
}

void sgSettingsSaveAppAuthTrusted(bool trusted) {
#if SG_APP_AUTH_ENABLE && SG_APP_AUTH_REMEMBER_TRUSTED
  sgAppAuthTrusted = trusted;
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return;
  sgPrefs.putBool("app_trust", sgAppAuthTrusted);
  sgPrefs.end();
#else
  (void)trusted;
#endif
}

void sgSettingsClearAppAuthTrusted() {
#if SG_APP_AUTH_ENABLE && SG_APP_AUTH_REMEMBER_TRUSTED
  sgAppAuthTrusted = false;
  if (sgPrefs.begin(SG_NVS_NAMESPACE, false)) {
    sgPrefs.putBool("app_trust", false);
    sgPrefs.end();
  }
#endif
#if SG_BT_MONITOR_ENABLE
  // หลังล้างเครื่องที่จำไว้ ให้ปิด Bluetooth ทันทีเพื่อกลับสู่ Privacy Mode จริง
  sgBtDisableMonitor();
#endif
}


// BETA66: ล้าง namespace ของ SUN DIAG GAUGE และคืนค่า runtime เป็น Default โดยไม่รีบูต
bool sgFactoryResetAllSettings() {
  sgBtDisableMonitor();
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return false;
  const bool ok = sgPrefs.clear();
  sgPrefs.end();

  sgBleBoundMac[0] = '\0';
  sgBleBoundName[0] = '\0';
  sgBleBoundValid = false;

  sgBrightnessMode = 0;
  sgThemeMode = 0;
  sgLanguage = SG_LANG_THAI;
  sgAutoDtcEnabled = true;
  sgSmoothLevel = SG_SMOOTH_BALANCED;
  sgFuelType = SG_FUEL_95;
  sgFuel91 = false;
  sgAccentTheme = SG_ACCENT_RED;
  sgPageLockEnabled = false;
  sgAppAuthTrusted = false;
  sgBtMonitorEnabled = false;
  sgGaugeSettings.ectAlertTempC = 105;
  sgGaugeSettings.afrLeanAlertThres = 15.5f;
  sgGaugeSettings.afrRichAlertThres = 11.5f;
  sgLastPageSavePending = false;
  sgLastPageSaved = SG_PAGE_GAUGE;
  sgLastPagePending = SG_PAGE_GAUGE;
  sgLastPageSaveDueMs = 0;
  return ok;
}

bool sgWifiCredentialsSave(const char *ssid, const char *password) {
  if (!ssid || !password) return false;
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, false)) return false;
  sgPrefs.putString("wifi_ssid", ssid);
  sgPrefs.putString("wifi_pass", password);
  sgPrefs.end();
  return true;
}

bool sgWifiCredentialsLoad(char *ssidOut, size_t ssidLen, char *passOut, size_t passLen) {
  if (!ssidOut || !passOut || ssidLen == 0 || passLen == 0) return false;
  ssidOut[0] = '\0';
  passOut[0] = '\0';
  if (!sgPrefs.begin(SG_NVS_NAMESPACE, true)) return false;
  String ssid = sgPrefs.getString("wifi_ssid", "");
  String pass = sgPrefs.getString("wifi_pass", "");
  sgPrefs.end();
  if (ssid.length() == 0) return false;
  ssid.toCharArray(ssidOut, ssidLen);
  pass.toCharArray(passOut, passLen);
  return true;
}
