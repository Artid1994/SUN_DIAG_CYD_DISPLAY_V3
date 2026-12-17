#pragma once
/*
 * 07_SG_UI_V2_ALL.h - SUN DIAG GAUGE UI V2/V3 (320x240, LVGL 8.3)
 * Unified theme engine, Pages 1-4 layouts/updaters, and global hold overlay.
 */

/*
 * 07_SG_UI_V2_ALL.h - Table of Contents
 * [SEC-01] Shared Theme & Top-Bar .......... 50-425
 * [SEC-02] Page 1 Gauge .................... 426-929
 * [SEC-03] Page 2 Live Data ................ 930-1209
 * [SEC-04] Page 3 DTC ...................... 1210-1394
 * [SEC-05] Page 4 Settings ................. 1395-2388
 * [SEC-06] Page 5 GPS Drag ................. 2389-3242
 */
#include <Arduino.h>
#include <Preferences.h>
#include <ctype.h>
#include <lvgl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "00_SG_Config.h"
#include "01_SG_Model.h"
#include "01A_SG_VehicleData.h"
#include "09_SG_Input.h"
#include "11_SG_Backlight.h"
#include "12_SG_NVStorage.h"
#include "02_SG_BleClient.h"    // sgBleStartPairScan()/sgBleBindDevice()/scan list
#include "16_SG_Language.h"
#include "23_SG_DTC_Database.h"
#include "25_SG_SmartHealth.h"

extern const lv_font_t sg_font_thai_14;
extern bool sPage4EditMode;

void sgUiShowNoticeText(SgTextId id, uint16_t durationMs);
void sgUiShowNotice(const char *text, uint16_t durationMs);
void sgSetPage(SgPage page);
void sgSettingsSaveLanguage();
void sgSettingsSavePageLock();
void sgSettingsSaveUserSettings();

// Weak linkage prevents multiple-definition errors if included in >1 translation unit.
__attribute__((weak)) uint32_t sgLastSwipeMs = 0;
__attribute__((weak)) volatile int8_t sgPendingPage = -1;

// === [SEC-01] SHARED THEME & TOP-BAR ==============================
// ================= CENTRAL V3 THEME & WIDGET ENGINE =================
namespace sgThemeV3 {

struct TopBar {
  lv_obj_t *bar = nullptr;
  lv_obj_t *pill = nullptr;
  lv_obj_t *pillLabel = nullptr;
  lv_obj_t *bleDot = nullptr;
  lv_obj_t *gpsDot = nullptr;
  lv_obj_t *bleTxt = nullptr;
  lv_obj_t *gpsTxt = nullptr;
  lv_obj_t *rule = nullptr;
  lv_obj_t *ecuDot = nullptr;
  lv_obj_t *ecuTxt = nullptr;
  lv_obj_t *bleBars[4] = {nullptr};
  lv_obj_t *gpsBars[4] = {nullptr};
};

static uint16_t sLdrFiltered = 2048;
static uint32_t sLdrLastMs = 0;
static bool sAutoNight = true;

inline void refreshAuto() {
  const uint32_t now = millis();
  if (now - sLdrLastMs < 500UL) return;
  sLdrLastMs = now;
  int raw = analogRead(34);
  if (raw < 0) raw = 0;
  if (raw > 4095) raw = 4095;
  sLdrFiltered = (uint16_t)((sLdrFiltered * 7U + (uint16_t)raw) / 8U);
  if (sLdrFiltered >= 220U) sAutoNight = false;
  else if (sLdrFiltered <= 60U) sAutoNight = true;
}

// Boot-Red minimalist palette (matches boot animation)
constexpr uint32_t BOOT_BG           = 0x000000;
constexpr uint32_t BOOT_CARD         = 0x111318;
constexpr uint32_t BOOT_CARD_SUB     = 0x242832;
constexpr uint32_t BOOT_BORDER       = 0x262B36;
constexpr uint32_t BOOT_RED          = 0xFF1638;
constexpr uint32_t BOOT_TEXT         = 0xF4F4F4;
constexpr uint32_t BOOT_DIM          = 0x9CA3AF;
constexpr uint32_t BOOT_GREEN        = 0x00E676;
constexpr uint32_t BOOT_AMBER        = 0xFFB800;

// Theme modes: 0=AUTO, 1=NIGHT, 2=DAY, 3=RACING, 4=NEON, 5=HRC
// AUTO resolves to NIGHT/DAY from the LDR; explicit dark modes stay dark.
inline uint8_t effectiveThemeMode() {
  if (sgThemeMode == 0) return sAutoNight ? 1 : 2;
  return sgThemeMode;
}

inline bool isDayLocked() {
  if (sgThemeMode == 2) return true;
  if (sgThemeMode == 0) return !sAutoNight;
  return false;
}

inline lv_color_t bg() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x05070A);
    case 2: return lv_color_hex(0xF1F5F9);
    case 3: return lv_color_hex(0x000000);
    case 4: return lv_color_hex(0x030712);
    default: return lv_color_hex(0x06080E); // 5 = HRC
  }
}

inline lv_color_t card() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x0F131A);
    case 2: return lv_color_hex(0xFFFFFF);
    case 3: return lv_color_hex(0x111318);
    case 4: return lv_color_hex(0x0B1324);
    default: return lv_color_hex(0x101522); // 5 = HRC
  }
}

inline lv_color_t cardSub() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x1B2230);
    case 2: return lv_color_hex(0xE2E8F0);
    case 3: return lv_color_hex(0x242832);
    case 4: return lv_color_hex(0x16223B);
    default: return lv_color_hex(0x1C2538); // 5 = HRC
  }
}

inline lv_color_t border() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x263042);
    case 2: return lv_color_hex(0x94A3B8);
    case 3: return lv_color_hex(0x3A1820);
    case 4: return lv_color_hex(0x155E75);
    default: return lv_color_hex(0x1D4ED8); // 5 = HRC
  }
}

inline lv_color_t text() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0xF4F6FA);
    case 2: return lv_color_hex(0x0F172A);
    case 3: return lv_color_hex(0xF4F4F4);
    case 4: return lv_color_hex(0xE0F2FE);
    default: return lv_color_hex(0xFFFFFF); // 5 = HRC
  }
}

inline lv_color_t dim() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x94A3B8);
    case 2: return lv_color_hex(0x475569);
    case 3: return lv_color_hex(0x9CA3AF);
    case 4: return lv_color_hex(0x67E8F9);
    default: return lv_color_hex(0x93C5FD); // 5 = HRC
  }
}

inline lv_color_t cyan() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x38BDF8);
    case 2: return lv_color_hex(0x0284C7);
    case 3: return lv_color_hex(0xFF1638);
    case 4: return lv_color_hex(0x00E5FF);
    default: return lv_color_hex(0x38BDF8); // 5 = HRC
  }
}

inline lv_color_t green() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x00E676);
    case 2: return lv_color_hex(0x087A2D);
    case 3: return lv_color_hex(0x00E676);
    case 4: return lv_color_hex(0x00E676);
    default: return lv_color_hex(0x00E676); // 5 = HRC
  }
}

inline lv_color_t amber() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0xFFB800);
    case 2: return lv_color_hex(0xB45309);
    case 3: return lv_color_hex(0xFFD21F);
    case 4: return lv_color_hex(0xFFB800);
    default: return lv_color_hex(0xFFB800); // 5 = HRC
  }
}

inline lv_color_t yellow() { return amber(); }

inline lv_color_t red() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0xFF2A3C);
    case 2: return lv_color_hex(0xC51616);
    case 3: return lv_color_hex(0xFF1638);
    case 4: return lv_color_hex(0xFF2A5F);
    default: return lv_color_hex(0xE60012); // 5 = HRC
  }
}

inline lv_color_t alert() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0xFF8A00);
    case 2: return lv_color_hex(0xD97706);
    case 3: return lv_color_hex(0xFF8A00);
    case 4: return lv_color_hex(0xFF8A00);
    default: return lv_color_hex(0xFF8A00); // 5 = HRC
  }
}

inline lv_color_t accent() {
  switch (effectiveThemeMode()) {
    case 1: return lv_color_hex(0x38BDF8);
    case 2: return lv_color_hex(0x0F766E);
    case 3: return lv_color_hex(0xFF1638);
    case 4: return lv_color_hex(0x00E676);
    default: return lv_color_hex(0xE60012); // 5 = HRC
  }
}

inline bool paletteChanged() {
  static bool init = false;
  static uint32_t last = 0;
  const uint32_t sig = bg().full * 7u + card().full * 13u + cardSub().full * 17u +
                       border().full * 19u + text().full * 23u + dim().full * 29u +
                       cyan().full * 31u + green().full * 37u + amber().full * 41u +
                       red().full * 43u + alert().full * 47u + accent().full * 53u;
  if (!init) { last = sig; init = true; return false; }
  if (sig == last) return false;
  last = sig;
  return true;
}

inline void refresh() {
  refreshAuto();
  sgDayThemeActive = isDayLocked();
}

inline lv_obj_t *rect(lv_obj_t *parent, int x, int y, int w, int h,
                      lv_color_t color, lv_opa_t opa, int radius) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, color, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(o, opa, LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 0, LV_PART_MAIN);
  lv_obj_set_style_radius(o, radius, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}


inline lv_obj_t *v3Slot(lv_obj_t *parent, int x, int y, int w, int h) {
  // Transparent zero-padding container: children positioned with
  // lv_obj_align() land exactly on the artwork coordinates (no LVGL pad shift).
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 0, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

inline lv_obj_t *label(lv_obj_t *parent, const char *txt, int x, int y, int w,
                       lv_color_t color, const lv_font_t *font,
                       lv_text_align_t align = LV_TEXT_ALIGN_LEFT) {
  lv_obj_t *o = lv_label_create(parent);
  lv_label_set_text(o, txt ? txt : "");
  lv_obj_set_pos(o, x, y);
  lv_obj_set_width(o, w);
  lv_obj_set_style_text_color(o, color, LV_PART_MAIN);
  lv_obj_set_style_text_font(o, font, LV_PART_MAIN);
  lv_obj_set_style_text_align(o, align, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_label_set_long_mode(o, LV_LABEL_LONG_CLIP);
  return o;
}

inline void setText(lv_obj_t *o, const char *txt) {
  if (!o) return;
  const char *safe = txt ? txt : "";
  const char *old = lv_label_get_text(o);
  if (!old || strcmp(old, safe) != 0) lv_label_set_text(o, safe);
}

inline void setTextColor(lv_obj_t *o, lv_color_t c) {
  if (!o) return;
  const lv_color_t old = lv_obj_get_style_text_color(o, LV_PART_MAIN);
  if (old.full != c.full) lv_obj_set_style_text_color(o, c, LV_PART_MAIN);
}

inline void buildTopBar(lv_obj_t *root, const char *pillText, TopBar &out,
                        int pillWidth = 94) {
  memset(&out, 0, sizeof(out));
  // Slim transparent header: no filled panel, only a 1px hairline at y=22.
  out.bar = v3Slot(root, 0, 0, 320, 22);
  lv_obj_add_flag(out.bar, LV_OBJ_FLAG_CLICKABLE);
  out.rule = rect(root, 0, 22, 320, 1, border(), LV_OPA_COVER, 0);

  // Compact crimson page title on the left (x=6, y=4).
  out.pill = nullptr;
  out.pillLabel = label(root, pillText ? pillText : "SUN DIAG", 6, 4, 160,
                        accent(), &lv_font_montserrat_12, LV_TEXT_ALIGN_LEFT);

  // BLE / GPS / ECU status on the right (x=154..314): label, dot, 4 bars.
  out.bleTxt = label(out.bar, "BLE", 154, 9, 22, dim(), &lv_font_montserrat_10);
  out.bleDot = rect(out.bar, 174, 14, 6, 6, red(), LV_OPA_COVER, 10000);
  for (int i = 0; i < 4; ++i) {
    const int h = 3 + i * 2;
    out.bleBars[i] = rect(out.bar, 182 + i * 5, 22 - h, 4, h, dim(), LV_OPA_70, 0);
  }

  out.gpsTxt = label(out.bar, "GPS", 206, 9, 22, dim(), &lv_font_montserrat_10);
  out.gpsDot = rect(out.bar, 226, 14, 6, 6, red(), LV_OPA_COVER, 10000);
  for (int i = 0; i < 4; ++i) {
    const int h = 3 + i * 2;
    out.gpsBars[i] = rect(out.bar, 234 + i * 5, 22 - h, 4, h, dim(), LV_OPA_70, 0);
  }

  out.ecuTxt = label(out.bar, "ECU", 258, 9, 24, dim(), &lv_font_montserrat_10);
  out.ecuDot = rect(out.bar, 282, 14, 6, 6, red(), LV_OPA_COVER, 10000);
}

inline void updateTopBar(TopBar &out, const char *pillText = nullptr) {
  if (pillText && out.pillLabel) setText(out.pillLabel, pillText);

  const bool bleOn = sgBtClientConnected;
  lv_obj_set_style_bg_color(out.bleDot, bleOn ? green() : red(), LV_PART_MAIN);

  int bleLevel = 0;
  if (bleOn && sgGauge.bleRssi != -127) {
    bleLevel = sgGauge.bleRssi <= -85 ? 1
             : (sgGauge.bleRssi <= -75 ? 2 : (sgGauge.bleRssi <= -65 ? 3 : 4));
  }

  const int gpsLevel = sgGauge.gpsSats >= 7 ? 4
                     : (sgGauge.gpsSats >= 5 ? 3
                     : (sgGauge.gpsSats >= 3 ? 2 : (sgGauge.gpsSats > 0 ? 1 : 0)));

  lv_obj_set_style_bg_color(out.gpsDot, gpsLevel ? green() : red(), LV_PART_MAIN);
  lv_obj_set_style_bg_color(out.ecuDot, sgGauge.ecuConnected ? green() : red(), LV_PART_MAIN);
  if (out.bleTxt) setTextColor(out.bleTxt, bleOn ? green() : dim());
  if (out.gpsTxt) setTextColor(out.gpsTxt, gpsLevel ? green() : dim());
  if (out.ecuTxt) setTextColor(out.ecuTxt, sgGauge.ecuConnected ? green() : dim());

  for (int i = 0; i < 4; ++i) {
    lv_obj_set_style_bg_color(out.bleBars[i], i < bleLevel ? green() : dim(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(out.bleBars[i], i < bleLevel ? LV_OPA_COVER : LV_OPA_30, LV_PART_MAIN);
    lv_obj_set_style_bg_color(out.gpsBars[i], i < gpsLevel ? green() : dim(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(out.gpsBars[i], i < gpsLevel ? LV_OPA_COVER : LV_OPA_30, LV_PART_MAIN);
  }
}

}  // namespace sgThemeV3

// ---- Smart warning banner (non-blocking top overlay) --------------------
// Defined at global scope because 25_SG_SmartHealth.h declares/calls it from its
// 250 ms tick. The screen is wiped with lv_obj_clean() on every page build
// (sgLvBuildPage), so sgBannerAttach() is called at the end of each build to
// (re)create the banner as the top-most child. It covers only the top-bar strip,
// is a plain non-clickable object (touch pass-through unaffected) and never
// blocks LVGL drawing. It hides once sgActiveWarning returns to SG_WARN_NONE;
// 25_SG_SmartHealth.h already enforces the 750 ms normal-clear confirmation.
struct SgWarningBanner {
  lv_obj_t *win = nullptr;
  lv_obj_t *label = nullptr;
  char cache[96] = {0};
};

static SgWarningBanner sWarningBanner;

static void sgBannerPaint() {
  if (!sWarningBanner.win || !sWarningBanner.label) return;

  const bool show = (sgActiveWarning != SG_WARN_NONE) &&
                    (sgActiveWarningSeverity >= SG_SMART_WARNING);
  if (!show) {
    if (!lv_obj_has_flag(sWarningBanner.win, LV_OBJ_FLAG_HIDDEN))
      lv_obj_add_flag(sWarningBanner.win, LV_OBJ_FLAG_HIDDEN);
    return;
  }

  char value[24] = {0};
  switch (sgActiveWarning) {
    case SG_WARN_BAT_LOW:
    case SG_WARN_BAT_HIGH:
      snprintf(value, sizeof(value), "%.1fV", sgActiveWarningValue10 / 10.0f);
      break;
    case SG_WARN_TEMP_HIGH:
    case SG_WARN_TEMP_DANGER:
      snprintf(value, sizeof(value), "%dC", sgActiveWarningValue10 / 10);
      break;
    case SG_WARN_AFR_LEAN:
    case SG_WARN_AFR_RICH:
      snprintf(value, sizeof(value), "%.1f", sgActiveWarningValue10 / 10.0f);
      break;
    default:
      break;
  }

  char txt[96];
  if (value[0]) snprintf(txt, sizeof(txt), "%s %s", sgSmartWarningText(false), value);
  else snprintf(txt, sizeof(txt), "%s", sgSmartWarningText(false));

  if (strcmp(txt, sWarningBanner.cache) != 0) {
    strncpy(sWarningBanner.cache, txt, sizeof(sWarningBanner.cache) - 1);
    sWarningBanner.cache[sizeof(sWarningBanner.cache) - 1] = '\0';
    lv_label_set_text(sWarningBanner.label, txt);
  }

  const bool danger = (sgActiveWarningSeverity == SG_SMART_DANGER);
  lv_obj_set_style_bg_color(sWarningBanner.win,
                           danger ? sgThemeV3::red() : sgThemeV3::amber(), LV_PART_MAIN);
  lv_obj_set_style_text_color(sWarningBanner.label, lv_color_hex(0x000000), LV_PART_MAIN);
  lv_obj_move_foreground(sWarningBanner.win);
  lv_obj_clear_flag(sWarningBanner.win, LV_OBJ_FLAG_HIDDEN);
}

// Call immediately after sgLvBuildPage() cleaned the screen: the previous banner
// was destroyed with it, so replace the stale handle (do not dereference it).
inline lv_obj_t *sgBannerAttach(lv_obj_t *screen) {
  if (!screen) return nullptr;

  sWarningBanner.win = lv_obj_create(screen);
  lv_obj_remove_style_all(sWarningBanner.win);
  lv_obj_set_size(sWarningBanner.win, 320, 20);
  lv_obj_set_pos(sWarningBanner.win, 0, 0);
  lv_obj_clear_flag(sWarningBanner.win, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(sWarningBanner.win, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(sWarningBanner.win, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_style_bg_opa(sWarningBanner.win, LV_OPA_COVER, LV_PART_MAIN);

  sWarningBanner.label = lv_label_create(sWarningBanner.win);
  lv_obj_set_style_text_font(sWarningBanner.label, &lv_font_montserrat_12, LV_PART_MAIN);
  lv_obj_set_style_text_align(sWarningBanner.label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  lv_obj_center(sWarningBanner.label);
  lv_obj_clear_flag(sWarningBanner.label, LV_OBJ_FLAG_SCROLLABLE);
  sWarningBanner.cache[0] = '\0';

  lv_obj_move_foreground(sWarningBanner.win);
  sgBannerPaint();
  return sWarningBanner.win;
}

inline void sgSmartHealthBannerUpdate() {
  sgBannerPaint();
}

inline void sgRequestPage(SgPage page) {
  // PAGE LOCK: swipe/save-exit ไม่ต้องตั้ง sgPendingPage ถ้าเปลี่ยนหน้าจริง
  if (sgPageLockEnabled && page != sgPage) {
    sgUiShowNotice(sgLanguageThai()
                     ? "หน้าล็อก - กดค้าง 2 วิ เพื่อปลด"
                     : "PAGE LOCKED - HOLD 2s TO UNLOCK",
                   1400);
    return;
  }
  const uint32_t now = millis();
  if (now - sgLastSwipeMs < 350UL) return;
  sgLastSwipeMs = now;
  sgPendingPage = (int8_t)page;
}

static void sgSwipeHandler(lv_event_t *event) {
  if (!event || event->code != LV_EVENT_GESTURE) return;
  const lv_dir_t dir = lv_indev_get_gesture_dir((lv_indev_t *)event->param);
  switch (dir) {
    case LV_DIR_LEFT:  sgRequestPage((SgPage)((sgPage + 1) % SG_PAGE_COUNT)); break;
    case LV_DIR_RIGHT: sgRequestPage((SgPage)((sgPage + SG_PAGE_COUNT - 1U) % SG_PAGE_COUNT)); break;
    default: break;
  }
}

// === [SEC-02] PAGE 1: MAIN TELEMETRY GAUGE ========================
// ================= PAGE 1: MAIN TELEMETRY GAUGE =================
#if SG_UI_V2_PAGE1
/* Large crisp speed digits: 64 px / 4 bpp DejaVu Sans Bold numeric font
 * (0x2D-0x39), generated by lv_font_conv into 22_SG_FontSpeed64.c.
 * Plain const lv_font_t, no transform_zoom: LVGL 8.4 drops label text when
 * zoom != 256 (transform layer renders 0 px).
 * Measured on host LVGL 8.4: line_height 76, base 16, "188" = 135x76,
 * "--" = 54x76, "0" = 45x76. */
LV_FONT_DECLARE(sgFontSpeed64);
namespace sgPage1V2 {

static constexpr const char *V2_NVS_NS = "sgauge_cfg";
static constexpr const char *V2_NVS_MIN = "tps_cal_min";
static constexpr const char *V2_NVS_MAX = "tps_cal_max";

static lv_obj_t *sRoot = nullptr;
static sgThemeV3::TopBar *sTopBar = nullptr;
static uint16_t sBuiltBg = 0;

static lv_obj_t *sRpmSeg[30] = {nullptr};
static lv_obj_t *sRpmValue = nullptr;
static lv_obj_t *sBleDot = nullptr;
static lv_obj_t *sModelBadge = nullptr;
static lv_obj_t *sModelLabel = nullptr;
static lv_obj_t *sSpeedValue = nullptr;
static lv_obj_t *sSatLabel = nullptr;
static lv_obj_t *sSpeedAccent = nullptr;
static lv_obj_t *sAfrValue = nullptr;
static lv_obj_t *sAfrStatus = nullptr;
static lv_obj_t *sAfrPill = nullptr;
static lv_obj_t *sAfrAccent = nullptr;
static lv_obj_t *sAfrCard = nullptr;
static lv_obj_t *sAfrBar = nullptr;
static lv_obj_t *sTempTitle = nullptr;
static lv_obj_t *sTempValue = nullptr;
static lv_obj_t *sTempCard = nullptr;
static lv_obj_t *sTempAccent = nullptr;
static lv_obj_t *sTempBar = nullptr;
static lv_obj_t *sTempStatus = nullptr;
static lv_obj_t *sTempPill = nullptr;
static lv_obj_t *sTpsValue = nullptr;
static lv_obj_t *sBatValue = nullptr;
static lv_obj_t *sBatStatus = nullptr;
static lv_obj_t *sModal = nullptr;
static lv_obj_t *sModalCard = nullptr;
static lv_obj_t *sModalNow = nullptr;
static lv_obj_t *sModalMin = nullptr;
static lv_obj_t *sModalMax = nullptr;
static lv_obj_t *sModalStep = nullptr;

static Preferences sCalPrefs;
static float sTpsMinV = 0.0f;
static float sTpsMaxV = 0.0f;
static uint8_t sCalStep = 0;
static bool sModalOpen = false;

static bool v3ContainsNoCase(const char *txt, const char *needle) {
  if (!txt || !needle || !needle[0]) return false;
  for (const char *start = txt; *start; ++start) {
    const char *a = start;
    const char *b = needle;
    while (*a && *b && toupper((unsigned char)*a) == toupper((unsigned char)*b)) {
      ++a;
      ++b;
    }
    if (!*b) return true;
  }
  return false;
}

static bool v3IsGearedModel() {
  return v3ContainsNoCase(sgModelName, "WAVE") || v3ContainsNoCase(sgModelName, "CUB");
}

inline float calibratedTpsPct() {
  if (sTpsMaxV > sTpsMinV + 0.05f) {
    return constrain((sgGauge.tpsVolt - sTpsMinV) * 100.0f /
                         (sTpsMaxV - sTpsMinV), 0.0f, 100.0f);
  }
  return (float)sgGauge.tps;
}

static void v3LoadCal() {
  if (sCalPrefs.begin(V2_NVS_NS, true)) {
    sTpsMinV = sCalPrefs.getFloat(V2_NVS_MIN, 0.0f);
    sTpsMaxV = sCalPrefs.getFloat(V2_NVS_MAX, 0.0f);
    sCalPrefs.end();
  }
}

static void v3SaveCal() {
  if (sCalPrefs.begin(V2_NVS_NS, false)) {
    sCalPrefs.putFloat(V2_NVS_MIN, sTpsMinV);
    sCalPrefs.putFloat(V2_NVS_MAX, sTpsMaxV);
    sCalPrefs.end();
  }
}

inline bool calibrationActive() { return sModalOpen; }

inline void openCalibration() {
  if (!sRoot || !sModal) return;
  v3LoadCal();
  sCalStep = 0;
  sModalOpen = true;
  lv_obj_clear_flag(sModal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(sModal);
}

inline void closeCalibration() {
  sModalOpen = false;
  if (sModal) lv_obj_add_flag(sModal, LV_OBJ_FLAG_HIDDEN);
}

inline void saveAndCloseCalibration() {
  if (!sModalOpen) return;
  v3SaveCal();
  closeCalibration();
}

inline uint8_t calibrationStep() { return sCalStep; }

inline void handleTap() {
  if (!sModalOpen) return;
  if (sCalStep == 0) {
    sTpsMinV = sgGauge.tpsVolt;
    sCalStep = 1;
  } else if (sCalStep == 1) {
    sTpsMaxV = sgGauge.tpsVolt;
    if (sTpsMaxV < sTpsMinV) {
      const float tmp = sTpsMinV;
      sTpsMinV = sTpsMaxV;
      sTpsMaxV = tmp;
    }
    sCalStep = 2;
  } else {
    v3SaveCal();
    closeCalibration();
  }
}

static void sOnCalClick(lv_event_t *) { openCalibration(); }
static void sOnModalTap(lv_event_t *event) {
  if (lv_event_get_target(event) == sModalCard) handleTap();
}
static void sOnCloseCalibration(lv_event_t *) { closeCalibration(); }

inline void teardown() {
  sRoot = nullptr;
  sTopBar = nullptr;
  for (int i = 0; i < 30; ++i) sRpmSeg[i] = nullptr;
  sRpmValue = nullptr;
  sBleDot = sModelBadge = sModelLabel = nullptr;
  sSpeedValue = sSatLabel = sSpeedAccent = nullptr;
  sAfrValue = sAfrStatus = sAfrPill = sAfrAccent = sAfrCard = sAfrBar = nullptr;
  sTempTitle = sTempValue = sTempCard = sTempAccent = nullptr;
  sTempBar = sTempStatus = sTempPill = nullptr;
  sTpsValue = sBatValue = sBatStatus = nullptr;
  sModal = sModalCard = sModalNow = sModalMin = sModalMax = sModalStep = nullptr;
  sModalOpen = false;
  sCalStep = 0;
}

inline lv_obj_t *p1Card(lv_obj_t *parent, int x, int y, int w, int h,
                        lv_color_t accent, lv_obj_t **accentOut) {
  lv_obj_t *c = sgThemeV3::rect(parent, x, y, w, h, sgThemeV3::card(),
                               LV_OPA_COVER, 4);
  lv_obj_set_style_border_width(c, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(c, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(c, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *a = sgThemeV3::rect(c, 0, 0, 2, h, accent, LV_OPA_COVER, 0);
  if (accentOut) *accentOut = a;
  return c;
}

inline lv_obj_t *p1Pill(lv_obj_t *parent, int y, int w, int h, lv_color_t bg,
                        lv_color_t fg, const char *txt, lv_obj_t **pillOut,
                        lv_obj_t **labelOut) {
  const int x = (76 - w) / 2;
  lv_obj_t *p = sgThemeV3::rect(parent, x, y, w, h, bg, LV_OPA_COVER, h / 2);
  lv_obj_t *t = sgThemeV3::label(parent, txt, x, y + 3, w, fg,
                                &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);
  if (pillOut) *pillOut = p;
  if (labelOut) *labelOut = t;
  return t;
}

inline void build(lv_obj_t *root) {
  teardown();
  sRoot = root;
  v3LoadCal();

  sgThemeV3::refresh();
  sBuiltBg = sgThemeV3::bg().full;
  lv_obj_set_style_bg_color(root, sgThemeV3::bg(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  // ---- Full-width tapered RPM bar: x=6,y=4,w=308,h=38 (no top bar) ------
  lv_obj_t *rpmCard = p1Card(root, 6, 4, 308, 38, sgThemeV3::border(), nullptr);
  lv_obj_set_style_radius(rpmCard, 2, LV_PART_MAIN);
  sgThemeV3::rect(rpmCard, 0, 0, 308, 2, sgThemeV3::accent(),
                  LV_OPA_COVER, 2);
  sgThemeV3::label(rpmCard, "RPM", 8, 2, 30, sgThemeV3::dim(),
                   &lv_font_montserrat_10);
  sRpmValue = sgThemeV3::label(rpmCard, "--", 40, 0, 156, sgThemeV3::text(),
                              &lv_font_montserrat_20, LV_TEXT_ALIGN_LEFT);

  // Compact BLE status dot + model badge inside the RPM card header (no top bar).
  sBleDot = sgThemeV3::rect(rpmCard, 294, 4, 6, 6, sgThemeV3::red(),
                           LV_OPA_COVER, 10000);
  sModelBadge = lv_obj_create(rpmCard);
  lv_obj_set_pos(sModelBadge, 206, 2);
  lv_obj_set_size(sModelBadge, 82, 16);
  lv_obj_set_style_bg_color(sModelBadge, sgThemeV3::cardSub(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sModelBadge, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(sModelBadge, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(sModelBadge, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(sModelBadge, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(sModelBadge, 10, LV_PART_MAIN);
  lv_obj_set_style_pad_all(sModelBadge, 0, LV_PART_MAIN);
  lv_obj_clear_flag(sModelBadge, LV_OBJ_FLAG_SCROLLABLE);
  sModelLabel = lv_label_create(sModelBadge);
  lv_label_set_text(sModelLabel, sgModelName[0] ? sgModelName : "SUN DIAG");
  lv_obj_set_style_text_font(sModelLabel, &lv_font_montserrat_10, LV_PART_MAIN);
  lv_obj_set_style_text_color(sModelLabel, sgThemeV3::text(), LV_PART_MAIN);
  lv_obj_center(sModelLabel);

  // 30 segments: x=9+i*10, w=8, gap=2, bottom y=36, max height 12px.
  for (int i = 0; i < 30; ++i) {
    const int x = 9 + i * 10;
    const int h = 6 + (i * 6) / 29;
    sRpmSeg[i] = sgThemeV3::rect(rpmCard, x, 36 - h, 8, h,
                                sgThemeV3::cardSub(), LV_OPA_COVER, 1);
  }

  // ---- Left column: AFR (x=6,y=46,w=76,h=142) ---------------------------
  sAfrCard = p1Card(root, 6, 46, 76, 142, sgThemeV3::border(), &sAfrAccent);
  sgThemeV3::label(sAfrCard, "AFR", 10, 5, 56, sgThemeV3::text(),
                   &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);
  sAfrValue = sgThemeV3::label(sAfrCard, "--.-", 10, 36, 56, sgThemeV3::text(),
                              &lv_font_montserrat_28, LV_TEXT_ALIGN_CENTER);
  sAfrBar = lv_bar_create(sAfrCard);
  lv_obj_set_pos(sAfrBar, 10, 82);
  lv_obj_set_size(sAfrBar, 56, 6);
  lv_bar_set_range(sAfrBar, 100, 180);
  lv_bar_set_value(sAfrBar, 100, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sAfrBar, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sAfrBar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(sAfrBar, 3, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sAfrBar, sgThemeV3::green(), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(sAfrBar, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(sAfrBar, 3, LV_PART_INDICATOR);
  p1Pill(sAfrCard, 114, 64, 16, sgThemeV3::green(), sgThemeV3::bg(), "[ OK ]",
         &sAfrPill, &sAfrStatus);

  // ---- Center hero: GPS SPEED (x=86,y=46,w=148,h=142) --------------------
  lv_obj_t *speedCard = p1Card(root, 86, 46, 148, 142, sgThemeV3::border(),
                              &sSpeedAccent);
  sgThemeV3::label(speedCard, "GPS SPEED", 8, 5, 76, sgThemeV3::dim(),
                   &lv_font_montserrat_10);
  sSatLabel = sgThemeV3::label(speedCard, "[0 SAT]", 86, 5, 56, sgThemeV3::dim(),
                              &lv_font_montserrat_10, LV_TEXT_ALIGN_RIGHT);
  sSpeedValue = sgThemeV3::label(speedCard, "--", 4, 32, 140, sgThemeV3::text(),
                                &sgFontSpeed64, LV_TEXT_ALIGN_CENTER);
  sgThemeV3::label(speedCard, "km/h", 0, 116, 148, sgThemeV3::dim(),
                   &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER);

  // ---- Right column: ECT / EOT (x=238,y=46,w=76,h=142) -------------------
  sTempCard = p1Card(root, 238, 46, 76, 142, sgThemeV3::border(), &sTempAccent);
  sTempTitle = sgThemeV3::label(sTempCard, "ECT", 10, 5, 56, sgThemeV3::text(),
                               &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);
  sTempValue = sgThemeV3::label(sTempCard, "--°", 10, 38, 56, sgThemeV3::text(),
                               &lv_font_montserrat_24, LV_TEXT_ALIGN_CENTER);
  sTempBar = lv_bar_create(sTempCard);
  lv_obj_set_pos(sTempBar, 10, 82);
  lv_obj_set_size(sTempBar, 56, 6);
  lv_bar_set_range(sTempBar, 30, 130);
  lv_bar_set_value(sTempBar, 30, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sTempBar, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sTempBar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(sTempBar, 3, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sTempBar, sgThemeV3::amber(), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(sTempBar, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(sTempBar, 3, LV_PART_INDICATOR);
  p1Pill(sTempCard, 114, 64, 16, sgThemeV3::green(), sgThemeV3::bg(),
         "NORMAL", &sTempPill, &sTempStatus);

  // ---- Bottom: TPS (x=6,y=192,w=151,h=44) - clickable calibration --------
  lv_obj_t *tpsCard = p1Card(root, 6, 192, 151, 44, sgThemeV3::border(), nullptr);
  sgThemeV3::label(tpsCard, "TPS", 10, 5, 30, sgThemeV3::text(),
                   &lv_font_montserrat_10);
  sTpsValue = sgThemeV3::label(tpsCard, "0%", 42, 13, 44, sgThemeV3::text(),
                              &lv_font_montserrat_20, LV_TEXT_ALIGN_LEFT);
  sgThemeV3::label(tpsCard, "[TAP: CAL]", 88, 22, 58, sgThemeV3::cyan(),
                   &lv_font_montserrat_10, LV_TEXT_ALIGN_RIGHT);
  lv_obj_add_flag(tpsCard, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(tpsCard, sOnCalClick, LV_EVENT_CLICKED, nullptr);

  // ---- Bottom: BATTERY (x=163,y=192,w=151,h=44) --------------------------
  lv_obj_t *batCard = p1Card(root, 163, 192, 151, 44, sgThemeV3::border(), nullptr);
  sgThemeV3::label(batCard, "BATTERY", 10, 5, 50, sgThemeV3::text(),
                   &lv_font_montserrat_10);
  sBatValue = sgThemeV3::label(batCard, "0.0V", 62, 13, 48, sgThemeV3::text(),
                              &lv_font_montserrat_20, LV_TEXT_ALIGN_LEFT);
  sBatStatus = sgThemeV3::label(batCard, "[ OK ]", 112, 22, 34, sgThemeV3::green(),
                               &lv_font_montserrat_10, LV_TEXT_ALIGN_RIGHT);

  // ---- TPS calibration modal (NVS min/max, 3 taps) ------------------------
  sModal = sgThemeV3::rect(root, 0, 0, 320, 240, lv_color_hex(0x000000), LV_OPA_70, 0);
  sModalCard = sgThemeV3::rect(sModal, 28, 46, 264, 148, sgThemeV3::card(),
                              LV_OPA_COVER, 4);
  lv_obj_set_style_border_width(sModalCard, 2, LV_PART_MAIN);
  lv_obj_set_style_border_color(sModalCard, sgThemeV3::red(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(sModalCard, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(sModalCard, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(sModalCard, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(sModalCard, sOnModalTap, LV_EVENT_CLICKED, nullptr);
  sgThemeV3::label(sModalCard, "TPS CALIBRATION / NVS", 12, 10, 210, sgThemeV3::amber(),
                   &lv_font_montserrat_12, LV_TEXT_ALIGN_CENTER);
  sModalNow = sgThemeV3::label(sModalCard, "TPS NOW  : -- V", 16, 32, 232, sgThemeV3::text(),
                              &lv_font_montserrat_12);
  sModalMin = sgThemeV3::label(sModalCard, "NVS MIN  : -- V", 16, 54, 232, sgThemeV3::cyan(),
                              &lv_font_montserrat_12);
  sModalMax = sgThemeV3::label(sModalCard, "NVS MAX  : -- V", 16, 76, 232, sgThemeV3::cyan(),
                              &lv_font_montserrat_12);
  sModalStep = sgThemeV3::label(sModalCard, "", 16, 106, 232, sgThemeV3::dim(),
                               &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);
  sgThemeV3::label(sModalCard, "TAP: NEXT (3x SAVE)  /  HOLD: CLOSE", 16, 126, 232,
                   sgThemeV3::dim(), &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);

  lv_obj_t *xBtn = lv_btn_create(sModalCard);
  lv_obj_set_pos(xBtn, 230, 2);
  lv_obj_set_size(xBtn, 28, 28);
  lv_obj_set_style_bg_opa(xBtn, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(xBtn, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(xBtn, 0, LV_PART_MAIN);
  lv_obj_t *xLabel = lv_label_create(xBtn);
  lv_label_set_text(xLabel, "X");
  lv_obj_set_style_text_font(xLabel, &lv_font_montserrat_14, LV_PART_MAIN);
  lv_obj_set_style_text_color(xLabel, sgThemeV3::amber(), LV_PART_MAIN);
  lv_obj_center(xLabel);
  lv_obj_add_flag(xBtn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(xBtn, sOnCloseCalibration, LV_EVENT_CLICKED, nullptr);

  lv_obj_add_flag(sModal, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_event_cb(sRoot, sgSwipeHandler, LV_EVENT_GESTURE, nullptr);
}

inline void update(uint32_t now) {
  if (!sRoot) return;
  char buf[64];

  sgThemeV3::refresh();
  if (sgThemeV3::paletteChanged()) {
    sgUiInvalidate();
    return;
  }
  if (sBuiltBg != sgThemeV3::bg().full) {
    sgUiInvalidate();
    return;
  }

  const bool bleOn = sgBtClientConnected;
  const bool geared = v3IsGearedModel();
  const uint16_t maxRpm = geared ? 10500 : 9500;
  const uint16_t rpm = sgGauge.rpm > maxRpm ? maxRpm : sgGauge.rpm;

  // ---- RPM value + 30 tapered segments -----------------------------------
  snprintf(buf, sizeof(buf), "%u", (unsigned)rpm);
  sgThemeV3::setText(sRpmValue, buf);
  lv_obj_set_style_bg_color(sBleDot, bleOn ? sgThemeV3::green() : sgThemeV3::red(),
                           LV_PART_MAIN);

  const int litSegs = (int)constrain((uint32_t)rpm * 30UL / maxRpm, 0UL, 30UL);
  for (int i = 0; i < 30; ++i) {
    lv_color_t c = sgThemeV3::text();
    if (i >= 20) c = lv_color_hex(0xFFB800);
    if (i >= 26) c = lv_color_hex(0xFF1638);
    lv_obj_set_style_bg_color(sRpmSeg[i],
                             i < litSegs ? c : sgThemeV3::cardSub(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sRpmSeg[i], LV_OPA_COVER, LV_PART_MAIN);
  }

  // ---- Center hero: GPS SPEED --------------------------------------------
  const bool speedLive = bleOn && sgGauge.gpsSats >= 3;
  if (speedLive) {
    snprintf(buf, sizeof(buf), "%u", (unsigned)sgGauge.speedKmh);
    sgThemeV3::setText(sSpeedValue, buf);
    sgThemeV3::setTextColor(sSpeedValue, sgThemeV3::text());
  } else {
    sgThemeV3::setText(sSpeedValue, "--");
    sgThemeV3::setTextColor(sSpeedValue, sgThemeV3::dim());
  }
  snprintf(buf, sizeof(buf), "[%u SAT]", (unsigned)sgGauge.gpsSats);
  sgThemeV3::setText(sSatLabel, buf);
  lv_obj_set_style_bg_color(sSpeedAccent, sgThemeV3::border(), LV_PART_MAIN);

  // ---- AFR (10.0..18.0 -> bar 100..180) ----------------------------------
  const float afrLean = sgGaugeSettings.afrLeanAlertThres > 0.0f
                            ? sgGaugeSettings.afrLeanAlertThres : 15.5f;
  const float afrRich = sgGaugeSettings.afrRichAlertThres > 0.0f
                            ? sgGaugeSettings.afrRichAlertThres : 11.5f;
  const float afrDisplay = (sgGauge.afr > 0.1f) ? sgFuelScaledAfr(sgGauge.afr) : 0.0f;
  if (afrDisplay > 0.1f) {
    snprintf(buf, sizeof(buf), "%.1f", afrDisplay);
    lv_color_t c = sgThemeV3::green();
    if (afrDisplay < afrRich) c = sgThemeV3::amber();
    else if (afrDisplay > afrLean) c = sgThemeV3::red();
    sgThemeV3::setText(sAfrValue, buf);
    sgThemeV3::setTextColor(sAfrValue, c);
    const char *st = (afrDisplay < afrRich) ? "RICH"
                    : ((afrDisplay > afrLean) ? "LEAN" : "OK");
    lv_obj_set_style_bg_color(sAfrPill, c, LV_PART_MAIN);
    sgThemeV3::setText(sAfrStatus, st);
    sgThemeV3::setTextColor(sAfrStatus, sgThemeV3::bg());
    lv_obj_set_style_bg_color(
        sAfrAccent, (afrDisplay < afrRich || afrDisplay > afrLean) ? c
                                                                    : sgThemeV3::border(),
        LV_PART_MAIN);
    lv_bar_set_value(sAfrBar, (int32_t)(100.0f + (afrDisplay - 10.0f) * 8.0f),
                     LV_ANIM_OFF);
  } else {
    sgThemeV3::setText(sAfrValue, "--.-");
    sgThemeV3::setTextColor(sAfrValue, sgThemeV3::dim());
    lv_obj_set_style_bg_color(sAfrPill, sgThemeV3::cardSub(), LV_PART_MAIN);
    sgThemeV3::setText(sAfrStatus, "--");
    sgThemeV3::setTextColor(sAfrStatus, sgThemeV3::dim());
    lv_obj_set_style_bg_color(sAfrAccent, sgThemeV3::border(), LV_PART_MAIN);
    lv_bar_set_value(sAfrBar, 100, LV_ANIM_OFF);
  }

  // ---- ECT / EOT (30..130C) ----------------------------------------------
  sgThemeV3::setText(sTempTitle, geared ? "EOT" : "ECT");
  const int16_t tempC = geared ? sgGauge.eotC : sgGauge.tempC;
  const int16_t ectAlert = sgGaugeSettings.ectAlertTempC > 0
                              ? (int16_t)sgGaugeSettings.ectAlertTempC : 105;
  const bool tempValid = (tempC > -40 && tempC < 250);
  const bool tempAlert = tempValid && tempC >= ectAlert;
  if (!tempValid) {
    sgThemeV3::setText(sTempValue, "--°");
    sgThemeV3::setTextColor(sTempValue, sgThemeV3::dim());
  } else {
    snprintf(buf, sizeof(buf), "%d°", (int)tempC);
    sgThemeV3::setText(sTempValue, buf);
    sgThemeV3::setTextColor(sTempValue, tempAlert ? lv_color_hex(0xFFFFFF)
                                                  : sgThemeV3::text());
  }
  lv_obj_set_style_bg_color(sTempCard,
                           tempAlert ? (sgThemeV3::isDayLocked() ? lv_color_hex(0xB91C1C)
                                                     : lv_color_hex(0x3A0A10))
                      : sgThemeV3::card(),
                           LV_PART_MAIN);
  lv_obj_set_style_bg_color(sTempAccent, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sTempPill,
                           tempAlert ? sgThemeV3::red() : sgThemeV3::green(),
                           LV_PART_MAIN);
  sgThemeV3::setText(sTempStatus, tempAlert ? "HOT!" : "NORMAL");
  sgThemeV3::setTextColor(sTempStatus,
                          tempAlert ? lv_color_hex(0xFFFFFF) : sgThemeV3::bg());
  lv_bar_set_value(sTempBar, tempValid ? (int32_t)tempC : 30, LV_ANIM_OFF);

  // ---- Bottom: TPS --------------------------------------------------------
  float tpsPct = calibratedTpsPct();
  snprintf(buf, sizeof(buf), "%u%%", (unsigned)(tpsPct + 0.5f));
  sgThemeV3::setText(sTpsValue, buf);
  lv_color_t tpsColor = tpsPct >= 90.0f ? sgThemeV3::amber() : sgThemeV3::text();
  sgThemeV3::setTextColor(sTpsValue, tpsColor);

  // ---- Bottom: BATTERY ----------------------------------------------------
  snprintf(buf, sizeof(buf), "%.1fV", sgGauge.batteryV);
  sgThemeV3::setText(sBatValue, buf);
  const bool batLow = sgGauge.batteryV < 11.8f;
  sgThemeV3::setTextColor(sBatValue, batLow ? sgThemeV3::red() : sgThemeV3::text());
  sgThemeV3::setTextColor(sBatStatus, batLow ? sgThemeV3::red() : sgThemeV3::green());

  // ---- TPS calibration modal (NVS min/max, 3 taps) ------------------------
  if (sModalOpen) {
    snprintf(buf, sizeof(buf), "TPS NOW  : %.2f V", sgGauge.tpsVolt);
    sgThemeV3::setText(sModalNow, buf);
    snprintf(buf, sizeof(buf), "NVS MIN  : %.2f V", sTpsMinV);
    sgThemeV3::setText(sModalMin, buf);
    snprintf(buf, sizeof(buf), "NVS MAX  : %.2f V", sTpsMaxV);
    sgThemeV3::setText(sModalMax, buf);
    if (sCalStep == 0) sgThemeV3::setText(sModalStep, "TAP TO CAPTURE MIN (CLOSED THROTTLE)");
    else if (sCalStep == 1) sgThemeV3::setText(sModalStep, "TAP TO CAPTURE MAX (FULL THROTTLE)");
    else sgThemeV3::setText(sModalStep, "TAP TO SAVE MIN/MAX TO NVS");
  }
}

inline void reloadCalibration() { v3LoadCal(); }

}  // namespace sgPage1V2
#endif  // SG_UI_V2_PAGE1

// === [SEC-03] PAGE 2: LIVE 18 SENSOR GRID =========================
// ================= PAGE 2: LIVE 18 SENSOR GRID =================
#if SG_UI_V2_PAGE2
namespace sgPage2V2 {

static constexpr int P2_COLS = 2;
static constexpr int P2_ROWS = 4;
static constexpr int P2_SLOTS = P2_COLS * P2_ROWS;              /* 8 per subpage */
static constexpr int P2_SUB_PAGES = 3;
static constexpr int P2_SLOT_TOTAL = P2_SUB_PAGES * P2_SLOTS;    /* 24 */
static constexpr int P2_CARD_W = 152;
static constexpr int P2_CARD_H = 50;
static constexpr int P2_X0 = 5;
static constexpr int P2_X1 = 163;
static constexpr int P2_Y0 = 4;
static constexpr int P2_GAP_Y = 5;
static constexpr int P2_NAV_Y = 220;
static constexpr int P2_NAV_H = 16;

static lv_obj_t *sRoot = nullptr;
static lv_obj_t *sCell[P2_SLOT_TOTAL] = {nullptr};
static lv_obj_t *sCellCard[P2_SLOT_TOTAL] = {nullptr};
static lv_obj_t *sCellName[P2_SLOT_TOTAL] = {nullptr};
static lv_obj_t *sCellAccent[P2_SLOT_TOTAL] = {nullptr};
static char sCellText[P2_SLOT_TOTAL][24] = {};
static lv_color_t sCellColor[P2_SLOT_TOTAL];
static lv_color_t sCellAccentColor[P2_SLOT_TOTAL];

static lv_obj_t *sPrevBtn = nullptr;
static lv_obj_t *sNextBtn = nullptr;
static lv_obj_t *sPageLabel = nullptr;
static uint8_t sSubPage = 0;

static lv_obj_t *sModal = nullptr;
static lv_obj_t *sModalTitle = nullptr;
static lv_obj_t *sModalUnit = nullptr;
static lv_obj_t *sModalNow = nullptr;
static lv_obj_t *sModalMin = nullptr;
static lv_obj_t *sModalMax = nullptr;
static lv_obj_t *sChart = nullptr;
static lv_chart_series_t *sChartSeries = nullptr;
static int sModalSensor = -1;
static bool sModalOpen = false;
static uint16_t sBuiltBg = 0;

/* 18 sensors, ordered by the three subpages:
 * 0 RPM, 1 SPEED, 2 AFR, 3 ECT, 4 TPS, 5 BAT, 6 IGN, 7 INJ
 * 8 TPS V, 9 ECT V, 10 IAT, 11 IAT V, 12 MAP, 13 MAP V, 14 O2, 15 IACV
 * 16 STFT, 17 LTFT
 */
static const char *const P2_NAMES[18] = {
  "RPM", "SPEED", "AFR", "ECT", "TPS", "BAT", "IGN", "INJ",
  "TPS V", "ECT V", "IAT", "IAT V", "MAP", "MAP V", "O2", "IACV",
  "STFT", "LTFT"
};
static const char *const P2_UNITS[18] = {
  "rpm", "km/h", "AFR", "°C", "%", "V", "deg", "ms",
  "V", "V", "°C", "V", "KPa", "V", "V", "pulse",
  "%", "%"
};

/* Each subpage is a 2x4 card grid. Subpage 2 has 6 clean empty slots. */
static constexpr int P2_SLOT_SUB[P2_SLOT_TOTAL] = {
  0, 0, 0, 0, 0, 0, 0, 0,
  1, 1, 1, 1, 1, 1, 1, 1,
  2, 2, -1, -1, -1, -1, -1, -1
};
static constexpr int P2_SLOT_SENSOR[P2_SLOT_TOTAL] = {
  0, 1, 2, 3, 4, 5, 6, 7,
  8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, -1, -1, -1, -1, -1, -1
};

enum : uint8_t { P2_NORMAL = 0, P2_WARN = 1, P2_ALERT = 2, P2_CRIT = 3, P2_DIM = 4 };

/* 18 * 60 * 4 B ring buffer = 4,320 B, plus 60-point chart arrays. */
static float sP2Ring[18][60] = {};
static uint8_t sP2Head[18] = {0};
static uint8_t sP2Count[18] = {0};
static lv_coord_t sP2ChartY[60] = {};
static lv_coord_t sP2ChartX[60] = {};

static float p2SensorFloat(int i);

static inline void p2MakeCard(lv_obj_t *o, lv_color_t fill) {
  if (!o) return;
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(o, fill, LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(o, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_color_t p2Accent(uint8_t st) {
  switch (st) {
    case P2_CRIT: return sgThemeV3::red();
    case P2_ALERT: return lv_color_hex(0xFF8A00);
    case P2_WARN: return sgThemeV3::yellow();
    case P2_DIM: return sgThemeV3::dim();
    default: return sgThemeV3::border();
  }
}

static void setCellIfChanged(int i, const char *txt, lv_color_t color) {
  if (i < 0 || i >= P2_SLOT_TOTAL || !sCell[i]) return;
  if (!txt) txt = "--";
  if (strcmp(sCellText[i], txt) != 0) {
    lv_label_set_text(sCell[i], txt);
    strncpy(sCellText[i], txt, sizeof(sCellText[i]) - 1);
    sCellText[i][sizeof(sCellText[i]) - 1] = '\0';
  }
  if (sCellColor[i].full != color.full) {
    lv_obj_set_style_text_color(sCell[i], color, LV_PART_MAIN);
    sCellColor[i] = color;
  }
}

static void setAccentIfChanged(int i, lv_color_t color) {
  if (i < 0 || i >= P2_SLOT_TOTAL || !sCellAccent[i]) return;
  if (sCellAccentColor[i].full != color.full) {
    lv_obj_set_style_bg_color(sCellAccent[i], color, LV_PART_MAIN);
    sCellAccentColor[i] = color;
  }
}

static void p2CloseModal() {
  sModalOpen = false;
  sModalSensor = -1;
  if (sModal) lv_obj_add_flag(sModal, LV_OBJ_FLAG_HIDDEN);
}

static void p2CloseModalEvent(lv_event_t *) { p2CloseModal(); }

static void p2RingMinMax(int sensor, float &mn, float &mx, int &count) {
  mn = 1.0e9f;
  mx = -1.0e9f;
  count = sP2Count[sensor];
  const int start = (int)((sP2Head[sensor] - sP2Count[sensor] + 60) % 60);
  for (int j = 0; j < count; ++j) {
    const float v = sP2Ring[sensor][(start + j) % 60];
    if (v < mn) mn = v;
    if (v > mx) mx = v;
  }
}

static void p2RefreshChart() {
  if (!sChart || !sChartSeries || sModalSensor < 0) return;
  const int sensor = sModalSensor;
  float mn = 0.0f, mx = 0.0f;
  int count = 0;
  p2RingMinMax(sensor, mn, mx, count);
  if (count == 0) { mn = 0.0f; mx = 0.0f; }
  else if (mn == mx) { mn -= 0.5f; mx += 0.5f; }
  const float pad = (mx - mn) * 0.10f;
  const float yMin = mn - pad;
  const float yMax = mx + pad;
  lv_coord_t cyMin = (lv_coord_t)(yMin * 100.0f);
  lv_coord_t cyMax = (lv_coord_t)(yMax * 100.0f);
  if (cyMax <= cyMin) cyMax = cyMin + 1;
  lv_chart_set_range(sChart, LV_CHART_AXIS_PRIMARY_Y, cyMin, cyMax);

  const int start = (int)((sP2Head[sensor] - sP2Count[sensor] + 60) % 60);
  for (int j = 0; j < 60; ++j) {
    const float v = (j < count) ? sP2Ring[sensor][(start + j) % 60] : 0.0f;
    sP2ChartY[j] = (lv_coord_t)(v * 100.0f);
  }
  lv_chart_set_ext_y_array(sChart, sChartSeries, sP2ChartY);

  if (sModalMin) {
    char buf[40];
    snprintf(buf, sizeof(buf), "MIN %.1f", mn);
    sgThemeV3::setText(sModalMin, buf);
  }
  if (sModalMax) {
    char buf[40];
    snprintf(buf, sizeof(buf), "MAX %.1f", mx);
    sgThemeV3::setText(sModalMax, buf);
  }
  if (sModalNow) {
    char buf[48];
    snprintf(buf, sizeof(buf), "NOW %.1f", p2SensorFloat(sensor));
    sgThemeV3::setText(sModalNow, buf);
  }
}

static void p2OpenModal(int sensor) {
  if (sensor < 0 || sensor >= 18) return;
  sModalSensor = sensor;
  sModalOpen = true;
  if (sModalTitle) sgThemeV3::setText(sModalTitle, P2_NAMES[sensor]);
  if (sModalUnit) sgThemeV3::setText(sModalUnit, P2_UNITS[sensor]);
  p2RefreshChart();
  if (sModal) lv_obj_clear_flag(sModal, LV_OBJ_FLAG_HIDDEN);
}

static void p2CardTap(lv_event_t *event) {
  const int i = (int)(intptr_t)lv_event_get_user_data(event);
  if (i < 0 || i >= P2_SLOT_TOTAL) return;
  p2OpenModal(P2_SLOT_SENSOR[i]);
}

static void p2ShowSubpage(int sub) {
  if (sub < 0 || sub >= P2_SUB_PAGES) return;
  if (sSubPage == sub) return;
  sSubPage = (uint8_t)sub;
  for (int i = 0; i < P2_SLOT_TOTAL; ++i) {
    if (!sCellCard[i]) continue;
    if (P2_SLOT_SUB[i] == sSubPage) lv_obj_clear_flag(sCellCard[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(sCellCard[i], LV_OBJ_FLAG_HIDDEN);
  }
  if (sPageLabel) {
    char buf[24];
    snprintf(buf, sizeof(buf), "PAGE %u/%u", (unsigned)sSubPage + 1U,
             (unsigned)P2_SUB_PAGES);
    sgThemeV3::setText(sPageLabel, buf);
  }
  if (sModalOpen) p2CloseModal();
}

static void p2PrevClick(lv_event_t *) {
  p2ShowSubpage((int)((sSubPage + P2_SUB_PAGES - 1U) % P2_SUB_PAGES));
}

static void p2NextClick(lv_event_t *) {
  p2ShowSubpage((int)((sSubPage + 1U) % P2_SUB_PAGES));
}

static void p2BuildCard(int i) {
  const int sensor = P2_SLOT_SENSOR[i];
  const int local = i % P2_SLOTS;
  const int col = local % P2_COLS;
  const int row = local / P2_COLS;
  const int x = (col == 0) ? P2_X0 : P2_X1;
  const int y = P2_Y0 + row * (P2_CARD_H + P2_GAP_Y);

  lv_obj_t *cell = sgThemeV3::v3Slot(sRoot, x, y, P2_CARD_W, P2_CARD_H);
  sCellCard[i] = cell;
  lv_obj_t *bg = sgThemeV3::rect(cell, 0, 0, P2_CARD_W, P2_CARD_H,
                                sgThemeV3::card(), LV_OPA_COVER, 3);
  p2MakeCard(bg, sgThemeV3::card());

  const lv_color_t accent = (sensor >= 0) ? sgThemeV3::border() : sgThemeV3::dim();
  sCellAccent[i] = sgThemeV3::rect(bg, 0, 0, 3, P2_CARD_H, accent,
                                  LV_OPA_COVER, 0);
  sCellName[i] = sgThemeV3::label(
      bg, sensor >= 0 ? P2_NAMES[sensor] : "EMPTY", 8, 3, 112,
      sgThemeV3::dim(), &lv_font_montserrat_10, LV_TEXT_ALIGN_LEFT);

  lv_obj_t *unitBg = sgThemeV3::rect(bg, 112, 3, 36, 15,
                                    sgThemeV3::cardSub(), LV_OPA_COVER, 8);
  sgThemeV3::label(unitBg, sensor >= 0 ? P2_UNITS[sensor] : "", 0, 0, 36,
                   sgThemeV3::dim(), &lv_font_montserrat_10,
                   LV_TEXT_ALIGN_CENTER);

  sCell[i] = sgThemeV3::label(bg, "--", 8, 22, 140, sgThemeV3::text(),
                             &lv_font_montserrat_22, LV_TEXT_ALIGN_RIGHT);

  if (sensor >= 0) {
    lv_obj_add_flag(cell, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(cell, p2CardTap, LV_EVENT_CLICKED,
                        (void *)(intptr_t)i);
  }
  sCellText[i][0] = '\0';
  sCellColor[i] = sgThemeV3::text();
  sCellAccentColor[i] = accent;
}

static void p2BuildNav() {
  auto makeBtn = [](lv_obj_t *parent, int x, const char *txt,
                    lv_color_t color, lv_obj_t **out) {
    lv_obj_t *b = lv_btn_create(parent);
    lv_obj_set_pos(b, x, P2_NAV_Y);
    lv_obj_set_size(b, 96, P2_NAV_H);
    lv_obj_set_style_bg_color(b, sgThemeV3::card(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(b, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(b, color, LV_PART_MAIN);
    lv_obj_set_style_border_opa(b, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(b, 3, LV_PART_MAIN);
    lv_obj_set_style_pad_all(b, 0, LV_PART_MAIN);
    lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_set_style_text_color(l, color, LV_PART_MAIN);
    lv_obj_center(l);
    *out = b;
  };

  makeBtn(sRoot, 20, "< PREV", sgThemeV3::accent(), &sPrevBtn);
  makeBtn(sRoot, 204, "NEXT >", sgThemeV3::accent(), &sNextBtn);
  sPageLabel = sgThemeV3::label(sRoot, "PAGE 1/3", 112, P2_NAV_Y + 1, 96,
                               sgThemeV3::text(), &lv_font_montserrat_12,
                               LV_TEXT_ALIGN_CENTER);

  lv_obj_add_event_cb(sPrevBtn, p2PrevClick, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(sNextBtn, p2NextClick, LV_EVENT_CLICKED, nullptr);
}

static void p2BuildModal() {
  sModal = sgThemeV3::rect(sRoot, 6, 6, 308, 228, sgThemeV3::card(),
                          LV_OPA_COVER, 4);
  lv_obj_set_style_border_width(sModal, 2, LV_PART_MAIN);
  lv_obj_set_style_border_color(sModal, sgThemeV3::accent(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(sModal, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(sModal, LV_OBJ_FLAG_SCROLLABLE);

  sModalTitle = sgThemeV3::label(sModal, "SENSOR", 12, 7, 218,
                                sgThemeV3::text(), &lv_font_montserrat_12,
                                LV_TEXT_ALIGN_LEFT);
  sModalUnit = sgThemeV3::label(sModal, "", 232, 9, 60, sgThemeV3::accent(),
                               &lv_font_montserrat_10, LV_TEXT_ALIGN_RIGHT);
  sModalNow = sgThemeV3::label(sModal, "NOW --", 12, 27, 280,
                              sgThemeV3::text(), &lv_font_montserrat_18,
                              LV_TEXT_ALIGN_LEFT);
  sModalMin = sgThemeV3::label(sModal, "MIN --", 12, 52, 280,
                              sgThemeV3::dim(), &lv_font_montserrat_10,
                              LV_TEXT_ALIGN_LEFT);
  sModalMax = sgThemeV3::label(sModal, "MAX --", 12, 64, 280,
                              sgThemeV3::dim(), &lv_font_montserrat_10,
                              LV_TEXT_ALIGN_LEFT);

  sChart = lv_chart_create(sModal);
  lv_obj_set_pos(sChart, 10, 78);
  lv_obj_set_size(sChart, 290, 138);
  lv_chart_set_type(sChart, LV_CHART_TYPE_LINE);
  lv_chart_set_point_count(sChart, 60);
  lv_chart_set_range(sChart, LV_CHART_AXIS_PRIMARY_Y, 0, 1);
  lv_chart_set_div_line_count(sChart, 4, 6);
  sChartSeries = lv_chart_add_series(sChart, sgThemeV3::accent(),
                                     LV_CHART_AXIS_PRIMARY_Y);
  lv_chart_set_series_color(sChart, sChartSeries, sgThemeV3::accent());
  for (int i = 0; i < 60; ++i) sP2ChartX[i] = i;
  lv_chart_set_ext_y_array(sChart, sChartSeries, sP2ChartY);

  lv_obj_t *xBtn = lv_btn_create(sModal);
  lv_obj_set_pos(xBtn, 262, 8);
  lv_obj_set_size(xBtn, 36, 28);
  lv_obj_set_style_bg_opa(xBtn, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(xBtn, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(xBtn, 0, LV_PART_MAIN);
  lv_obj_clear_flag(xBtn, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *xLabel = lv_label_create(xBtn);
  lv_label_set_text(xLabel, "X");
  lv_obj_set_style_text_font(xLabel, &lv_font_montserrat_14, LV_PART_MAIN);
  lv_obj_set_style_text_color(xLabel, sgThemeV3::amber(), LV_PART_MAIN);
  lv_obj_center(xLabel);
  lv_obj_add_event_cb(xBtn, (lv_event_cb_t)p2CloseModalEvent, LV_EVENT_CLICKED,
                      nullptr);

  lv_obj_add_flag(sModal, LV_OBJ_FLAG_HIDDEN);
}

static void teardown() {
  sRoot = nullptr;
  sSubPage = 0xFF;
  sModalOpen = false;
  sModalSensor = -1;
  if (sModal) lv_obj_add_flag(sModal, LV_OBJ_FLAG_HIDDEN);
  sPrevBtn = sNextBtn = sPageLabel = nullptr;
  sChartSeries = nullptr;
  sChart = nullptr;
  for (int i = 0; i < P2_SLOT_TOTAL; ++i) {
    sCell[i] = nullptr;
    sCellCard[i] = nullptr;
    sCellName[i] = nullptr;
    sCellAccent[i] = nullptr;
    sCellText[i][0] = '\0';
    sCellColor[i] = sgThemeV3::border();
    sCellAccentColor[i] = sgThemeV3::border();
  }
}

static float p2SensorFloat(int i) {
  switch (i) {
    case 0: return (float)sgGauge.rpm;
    case 1: return (sgBtClientConnected && sgGauge.gpsSats >= 3)
                   ? (float)sgGauge.speedKmh : 0.0f;
    case 2: return (sgGauge.afr > 0.1f) ? sgFuelScaledAfr(sgGauge.afr) : 0.0f;
    case 3: return (float)sgGauge.tempC;
    case 4: return sgPage1V2::calibratedTpsPct();
    case 5: return (float)sgGauge.batteryV;
    case 6: return (float)sgGauge.ignitionDeg;
    case 7: return (float)sgGauge.injectorMs;
    case 8: return (float)sgGauge.tpsVolt;
    case 9: return (float)sgGauge.ectVolt;
    case 10: return (float)sgGauge.iatC;
    case 11: return (float)sgGauge.iatVolt;
    case 12: return (float)sgGauge.mapKpa;
    case 13: return (float)sgGauge.mapVolt;
    case 14: return (float)sgGauge.o2Volt;
    case 15: return (float)sgGauge.iacvPulse;
    case 16: return (float)sgGauge.stftPct;
    case 17: return (float)sgGauge.ltftPct;
    default: return 0.0f;
  }
}

static void p2SensorText(int i, char *out, size_t n, lv_color_t &color,
                        uint8_t &state) {
  const int ectAlert = (sgGaugeSettings.ectAlertTempC > 0)
                           ? sgGaugeSettings.ectAlertTempC : 105;
  const float afrLean = (sgGaugeSettings.afrLeanAlertThres > 0.0f)
                           ? sgGaugeSettings.afrLeanAlertThres : 15.5f;
  const float afrRich = (sgGaugeSettings.afrRichAlertThres > 0.0f)
                           ? sgGaugeSettings.afrRichAlertThres : 11.5f;
  const float afrDisplay = (sgGauge.afr > 0.1f) ? sgFuelScaledAfr(sgGauge.afr) : 0.0f;
  const bool gpsLive = (sgBtClientConnected && sgGauge.gpsSats >= 3);

  color = sgThemeV3::text();
  state = P2_NORMAL;
  out[0] = '\0';

  switch (i) {
    case 0: {
      snprintf(out, n, "%u", (unsigned)sgGauge.rpm);
      if (sgGauge.rpm >= 9500) { color = sgThemeV3::red(); state = P2_CRIT; }
      else if (sgGauge.rpm >= 8500) { color = sgThemeV3::alert(); state = P2_ALERT; }
      else if (sgGauge.rpm >= 7000) { color = sgThemeV3::yellow(); state = P2_WARN; }
      break;
    }
    case 1:
      if (gpsLive) snprintf(out, n, "%u", (unsigned)sgGauge.speedKmh);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 2:
      if (afrDisplay > 0.1f) {
        snprintf(out, n, "%.1f", afrDisplay);
        if (afrDisplay > afrLean + 1.0f || afrDisplay < afrRich - 1.0f) {
          color = sgThemeV3::red(); state = P2_CRIT;
        } else if (afrDisplay > afrLean - 1.0f || afrDisplay < afrRich + 1.0f) {
          color = sgThemeV3::amber(); state = P2_WARN;
        }
      } else {
        snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM;
      }
      break;
    case 3: {
      const int16_t tempC = sgGauge.tempC;
      snprintf(out, n, "%dC", (int)tempC);
      if (tempC > ectAlert + 10) { color = sgThemeV3::red(); state = P2_CRIT; }
      else if (tempC > ectAlert) { color = sgThemeV3::alert(); state = P2_ALERT; }
      else if (tempC > ectAlert - 5) { color = sgThemeV3::amber(); state = P2_WARN; }
      break;
    }
    case 4:
      snprintf(out, n, "%.1f%%", (double)sgPage1V2::calibratedTpsPct());
      break;
    case 5:
      snprintf(out, n, "%.1fV", (double)sgGauge.batteryV);
      if (sgGauge.batteryV < 11.5f) { color = sgThemeV3::red(); state = P2_CRIT; }
      else if (sgGauge.batteryV < 12.0f) { color = sgThemeV3::amber(); state = P2_WARN; }
      else color = sgThemeV3::green();
      break;
    case 6:
      snprintf(out, n, "%+.1fD", (double)sgGauge.ignitionDeg);
      break;
    case 7:
      snprintf(out, n, "%.2fM", (double)sgGauge.injectorMs);
      break;
    case 8:
      if (sgGauge.t17Ok) snprintf(out, n, "%.2fV", (double)sgGauge.tpsVolt);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 9:
      if (sgGauge.t17Ok) snprintf(out, n, "%.2fV", (double)sgGauge.ectVolt);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 10:
      if (sgGauge.t17Ok) snprintf(out, n, "%dC", (int)sgGauge.iatC);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 11:
      if (sgGauge.t17Ok) snprintf(out, n, "%.2fV", (double)sgGauge.iatVolt);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 12:
      if (sgGauge.t17Ok) snprintf(out, n, "%.1fK", (double)sgGauge.mapKpa);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 13:
      if (sgGauge.t17Ok) snprintf(out, n, "%.2fV", (double)sgGauge.mapVolt);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 14:
      if (sgGauge.t17Ok) snprintf(out, n, "%.2fV", (double)sgGauge.o2Volt);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 15:
      if (sgGauge.t17Ok) snprintf(out, n, "%u", (unsigned)sgGauge.iacvPulse);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 16:
      if (sgGauge.t20Ok) snprintf(out, n, "%+.1f%%", (double)sgGauge.stftPct);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    case 17:
      if (sgGauge.t20Ok) snprintf(out, n, "%+.1f%%", (double)sgGauge.ltftPct);
      else { snprintf(out, n, "--"); color = sgThemeV3::dim(); state = P2_DIM; }
      break;
    default:
      snprintf(out, n, "--");
      color = sgThemeV3::dim();
      state = P2_DIM;
      break;
  }
}

static void p2PushSample(int sensor, float value) {
  if (sensor < 0 || sensor >= 18) return;
  sP2Ring[sensor][sP2Head[sensor]] = value;
  sP2Head[sensor] = (uint8_t)((sP2Head[sensor] + 1U) % 60U);
  if (sP2Count[sensor] < 60U) sP2Count[sensor]++;
}

static void p2RefreshCards() {
  for (int i = 0; i < P2_SLOT_TOTAL; ++i) {
    const int sensor = P2_SLOT_SENSOR[i];
    if (sensor < 0) {
      setCellIfChanged(i, "--", sgThemeV3::dim());
      setAccentIfChanged(i, sgThemeV3::dim());
      continue;
    }
    char txt[32];
    lv_color_t color = sgThemeV3::text();
    uint8_t state = P2_NORMAL;
    p2SensorText(sensor, txt, sizeof(txt), color, state);
    setCellIfChanged(i, txt, color);
    setAccentIfChanged(i, p2Accent(state));
  }
}

inline void build(lv_obj_t *root) {
  teardown();
  sRoot = root;
  sgThemeV3::refresh();
  sBuiltBg = sgThemeV3::bg().full;
  lv_obj_set_style_bg_color(root, sgThemeV3::bg(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  for (int i = 0; i < P2_SLOT_TOTAL; ++i) p2BuildCard(i);
  p2BuildNav();
  p2BuildModal();
  p2ShowSubpage(0);
  lv_obj_add_event_cb(sRoot, sgSwipeHandler, LV_EVENT_GESTURE, nullptr);
}

inline void update() {
  if (!sRoot) return;
  sgThemeV3::refresh();
  if (sgThemeV3::paletteChanged()) {
    sgUiInvalidate();
    return;
  }
  if (sBuiltBg != sgThemeV3::bg().full) {
    sgUiInvalidate();
    return;
  }

  for (int i = 0; i < 18; ++i) p2PushSample(i, p2SensorFloat(i));
  p2RefreshCards();
  if (sModalOpen) p2RefreshChart();
}

}  // namespace sgPage2V2
#endif  // SG_UI_V2_PAGE2

// === [SEC-04] PAGE 3: DTC DIAGNOSTIC ===============================
// ================= PAGE 3: DTC DIAGNOSTIC =================
#if SG_UI_V2_PAGE3
namespace sgPage3V2 {

static constexpr int P3_MAX_LINES = 5;

static lv_obj_t *sRoot = nullptr;
static lv_obj_t *sStatus = nullptr;
static lv_obj_t *sSummary = nullptr;
static lv_obj_t *sList = nullptr;
static lv_obj_t *sBtnRead = nullptr;
static lv_obj_t *sBtnClear = nullptr;
static lv_obj_t *sBtnReadLabel = nullptr;
static lv_obj_t *sBtnClearLabel = nullptr;
static lv_obj_t *sHint = nullptr;
static uint16_t sBuiltBg = 0;

static char sSummaryCache[48] = {0};
static char sListCache[P3_MAX_LINES * 52 + 1] = {0};

static bool bleMode() { return sgBtClientConnected || sgGauge.ecuConnected; }
static bool readArmed() {
  return sgDtcCanRead();
}
static bool clearArmed() {
  return readArmed() && sgDtc.readOk && sgDtc.count > 0 && !sgDtc.clearUsedThisIgnition &&
         !sgDtc.busy && sgGauge.batteryV >= 11.5f;
}

static inline void p3MakeBar(lv_obj_t *o) {
  if (!o) return;
  // Top bar is the slim transparent header from sgThemeV3::buildTopBar;
  // never repaint it opaque here.
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_bg_color(o, sgThemeV3::bg(), LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 0, LV_PART_MAIN);
  lv_obj_set_style_border_color(o, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(o, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static inline void p3MakeCard(lv_obj_t *o, lv_color_t fill) {
  if (!o) return;
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(o, fill, LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(o, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 4, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static void sOnDtcReadClick(lv_event_t *) {
  if (!readArmed()) return;
  const bool ok = sgDtcRead();
  if (ok && sgDtc.count == 0) ::sgUiShowNoticeText(SG_TEXT_NO_CODE, 2600);
  sgUiInvalidate();
}

static void sOnDtcClearClick(lv_event_t *) {
  if (!clearArmed()) return;
  if (sgDtcClear()) sgUiInvalidate();
}

static lv_obj_t *p3Button(lv_obj_t *parent, int x, int y, int w, int h,
                          const char *label, lv_color_t accent) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_pos(btn, x, y);
  lv_obj_set_size(btn, w, h);
  lv_obj_set_style_bg_color(btn, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(btn, 2, LV_PART_MAIN);
  lv_obj_set_style_border_color(btn, accent, LV_PART_MAIN);
  lv_obj_set_style_border_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(btn, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(btn, 0, LV_PART_MAIN);
  lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *l = lv_label_create(btn);
  lv_label_set_text(l, label);
  lv_obj_set_style_text_color(l, accent, LV_PART_MAIN);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_16, LV_PART_MAIN);
  lv_obj_set_style_pad_all(l, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(l, 0, LV_PART_MAIN);
  lv_obj_set_style_border_opa(l, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_center(l);
  return btn;
}

static void styleButton(lv_obj_t *btn, lv_obj_t *lbl, bool armed, lv_color_t on) {
  // Opaque card surface; armed/disarmed is expressed by a 2px border + text.
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(btn, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_border_width(btn, armed ? 2 : 1, LV_PART_MAIN);
  lv_obj_set_style_border_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_color(btn, armed ? on : sgThemeV3::dim(), LV_PART_MAIN);
  sgThemeV3::setTextColor(lbl, armed ? on : sgThemeV3::dim());
}

inline void teardown() {
  sRoot = nullptr;
  sStatus = sSummary = sList = nullptr;
  sBtnRead = sBtnClear = sBtnReadLabel = sBtnClearLabel = sHint = nullptr;
  sSummaryCache[0] = '\0';
  sListCache[0] = '\0';
}

inline void build(lv_obj_t *root) {
  teardown();
  sRoot = root;

  sgThemeV3::refresh();
  sBuiltBg = sgThemeV3::bg().full;
  lv_obj_set_style_bg_color(root, sgThemeV3::bg(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  // Opaque root surface only - no bitmap backdrop (assets removed to save flash).

  // Status banner x=5,y=4,w=310,h=42 with a 2px crimson top bar.
  lv_obj_t *banner = sgThemeV3::rect(root, 5, 4, 310, 42, sgThemeV3::card(), LV_OPA_COVER, 3);
  p3MakeCard(banner, sgThemeV3::card());
  sgThemeV3::rect(banner, 0, 0, 310, 2, sgThemeV3::red(), LV_OPA_COVER, 0);
  sgThemeV3::label(banner, "DTC STATUS", 6, 0, 90, sgThemeV3::dim(), &lv_font_montserrat_10);
  sStatus = sgThemeV3::label(banner, "--", 100, 13, 200, sgThemeV3::yellow(), &lv_font_montserrat_12);
  sSummary = sgThemeV3::label(banner, "CUR 0  PAST 0  TOTAL 0", 6, 28, 300,
                              sgThemeV3::accent(), &lv_font_montserrat_10);

  // Fault-code box x=5,y=50,w=310,h=136 with a 2px crimson top bar.
  lv_obj_t *box = sgThemeV3::rect(root, 5, 50, 310, 136, sgThemeV3::card(), LV_OPA_COVER, 3);
  p3MakeCard(box, sgThemeV3::card());
  sgThemeV3::rect(box, 0, 0, 310, 2, sgThemeV3::red(), LV_OPA_COVER, 0);
  sgThemeV3::label(box, "FAULT CODES (MAX 5)", 6, 4, 300, sgThemeV3::dim(), &lv_font_montserrat_10);
  sList = sgThemeV3::label(box, "--", 6, 19, 300, sgThemeV3::text(), &sg_font_thai_14);

  sBtnRead = p3Button(root, 5, 188, 152, 34, "READ DTC", sgThemeV3::accent());
  sBtnClear = p3Button(root, 163, 188, 152, 34, "CLEAR DTC", sgThemeV3::red());
  sBtnReadLabel = lv_obj_get_child(sBtnRead, 0);
  sBtnClearLabel = lv_obj_get_child(sBtnClear, 0);
  lv_obj_add_event_cb(sBtnRead, sOnDtcReadClick, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(sBtnClear, sOnDtcClearClick, LV_EVENT_CLICKED, nullptr);

  sHint = sgThemeV3::label(root, "IO35: TAP NEXT | HOLD 0.8s READ/CLEAR", 6, 226, 308,
                           sgThemeV3::dim(), &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);
  lv_obj_add_event_cb(sRoot, sgSwipeHandler, LV_EVENT_GESTURE, nullptr);
}

inline void update() {
  if (!sRoot) return;
  sgThemeV3::refresh();
  if (sgThemeV3::paletteChanged()) {
    sgUiInvalidate();
    return;
  }
  if (sBuiltBg != sgThemeV3::bg().full) {
    sgUiInvalidate();
    return;
  }

  sgThemeV3::setText(sStatus, sgDtc.status[0] ? sgDtc.status : "READY TO READ");
  char sum[48];
  snprintf(sum, sizeof(sum), "CUR %u   PAST %u   TOTAL %u",
           (unsigned)sgDtc.currentCount, (unsigned)sgDtc.pastCount, (unsigned)sgDtc.count);
  if (strcmp(sSummaryCache, sum) != 0) {
    strncpy(sSummaryCache, sum, sizeof(sSummaryCache) - 1);
    sSummaryCache[sizeof(sSummaryCache) - 1] = '\0';
    sgThemeV3::setText(sSummary, sum);
  }

  if (sgDtc.busy) sgThemeV3::setTextColor(sStatus, sgThemeV3::yellow());
  else if (sgDtc.readOk && sgDtc.count > 0) sgThemeV3::setTextColor(sStatus, sgThemeV3::red());
  else if (sgDtc.readOk || !bleMode()) sgThemeV3::setTextColor(sStatus, sgThemeV3::green());
  else sgThemeV3::setTextColor(sStatus, sgThemeV3::dim());

  char list[P3_MAX_LINES * 160 + 1] = {0};
  size_t used = 0;
  const SgProfileId profile = sgProfile ? sgProfile->id : SG_PROFILE_UNKNOWN;
  for (int i = 0; i < P3_MAX_LINES; ++i) {
    const char *src = (sgDtc.readOk && i < sgDtc.count) ? sgDtc.lines[i] : "";
    if (!src[0]) continue;
    // Resolve "P 01-01 UNKNOWN DTC" -> "01-01 [ค้างจำ] ... (Thai fault)".
    // Unknown pairs keep the original placeholder (never guessed).
    char formatted[160] = {0};
    sgDtcFormatLine(src, formatted, sizeof(formatted), profile);
    const size_t n = strlen(formatted);
    if (n == 0) continue;
    if (used + n + 2 > sizeof(list)) break;
    if (used) list[used++] = '\n';
    memcpy(list + used, formatted, n);
    used += n;
  }
  list[used] = '\0';

  if (!used) {
    if (!bleMode()) {
      snprintf(list, sizeof(list), "เชื่อม ECU (ติดเครื่อง)");
    } else if (sgDtc.busy) {
      snprintf(list, sizeof(list), "กำลังอ่าน/ล้างโค้ด...");
    } else if (sgGauge.rpm > 0) {
      snprintf(list, sizeof(list), "เครื่องกำลังทำงาน - กันการอ่าน/ล้าง");
    } else if (sgDtc.readOk && sgDtc.count == 0) {
      snprintf(list, sizeof(list), "ไม่พบรหัสเสียในระบบ");
    } else if (!sgDtc.readOk) {
      snprintf(list, sizeof(list), "เปิดกุญแจ ดับเครื่อง แล้วกดอ่านโค้ด");
    } else {
      snprintf(list, sizeof(list), "โหมดรับข้อมูล BLE (อ่านอย่างเดียว)");
    }
  }
  if (strcmp(sListCache, list) != 0) {
    strncpy(sListCache, list, sizeof(sListCache) - 1);
    sListCache[sizeof(sListCache) - 1] = '\0';
    sgThemeV3::setText(sList, list);
  }
  sgThemeV3::setTextColor(sList, (sgDtc.readOk && sgDtc.count > 0) ? sgThemeV3::text() : sgThemeV3::dim());

  styleButton(sBtnRead, sBtnReadLabel, readArmed(), sgThemeV3::accent());
  styleButton(sBtnClear, sBtnClearLabel, clearArmed(), sgThemeV3::red());
  sgThemeV3::setText(sHint, "IO35: TAP NEXT | HOLD 0.8s READ/CLEAR");
}

}  // namespace sgPage3V2
#endif  // SG_UI_V2_PAGE3

// === [SEC-05] PAGE 4: SETTINGS =================
// ================= PAGE 4: SETTINGS =================
#if SG_UI_V2_PAGE4
// Wi-Fi AP OTA mode (implemented in 10_SG_OTA.h). Page 4 calls enter; the
// loop() calls sgOtaTask() to poll the AP/server and paint the LVGL screen.
// Declared OUTSIDE the namespace so the definitions in 10_SG_OTA.h match.
void sgOtaEnterMode();
void sgOtaExitMode();
bool otaModeActive();
namespace sgOtaWeb {
bool startPortal();
void tick();
}
namespace sgPage4V2 {

static constexpr int P4_ROWS = 8;
static constexpr int P4_CARD_W = 154;
static constexpr int P4_CARD_H = 44;
static constexpr int P4_ROW_Y[4] = {4, 48, 92, 136};
static constexpr int P4_ACTION_Y = 206;
static constexpr int P4_ACTION_H = 30;
static constexpr int P4_ACTION_W = 74;

struct P4Row {
  lv_obj_t *cont = nullptr;
  lv_obj_t *accent = nullptr;
  lv_obj_t *title = nullptr;
  lv_obj_t *value = nullptr;
};

static inline void p4MakeBar(lv_obj_t *o) {
  if (!o) return;
  // Top bar is the slim transparent header from sgThemeV3::buildTopBar;
  // never repaint it opaque here.
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_bg_color(o, sgThemeV3::bg(), LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 0, LV_PART_MAIN);
  lv_obj_set_style_border_color(o, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(o, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *sRoot = nullptr;
static lv_obj_t *sActionBtn[4] = {nullptr};
static lv_obj_t *sActionLabel[4] = {nullptr};
static lv_obj_t *sToast = nullptr;
static lv_obj_t *sToastLabel = nullptr;
static lv_obj_t *sEditBadge = nullptr;
static P4Row sRow[P4_ROWS];
static char sRowVal[P4_ROWS][24];

static bool sUnlocked = false;
static uint32_t sToastUntil = 0;
static uint32_t sUnlockClickGuardUntil = 0;
static uint32_t sLastP4TapMs = 0;
static uint8_t sSelRow = 0xFF;
static uint16_t sBuiltBg = 0;
static uint32_t sActionUntil[4] = {0, 0, 0, 0};
static bool sFactoryArmed = false;
static uint32_t sFactoryArmedAt = 0;

// BLE pair modal / trigger (Page 4)
static lv_obj_t *sPairModal = nullptr;
static lv_obj_t *sPairStatusName = nullptr;
static lv_obj_t *sPairStatusMac = nullptr;
static lv_obj_t *sPairNoDevices = nullptr;
static lv_obj_t *sPairRow[6] = {nullptr};
static lv_obj_t *sPairRowName[6] = {nullptr};
static lv_obj_t *sPairRowMeta[6] = {nullptr};
static lv_obj_t *sPairRowRssi[6] = {nullptr};
static char sPairRowMacBuf[6][18] = {};
static char sPairRowNameBuf[6][32] = {};
static lv_obj_t *sPairTrigger = nullptr;
static lv_obj_t *sPairTriggerLabel = nullptr;

static void teardown() {
  sRoot = nullptr;
  for (int i = 0; i < 4; ++i) {
    sActionBtn[i] = nullptr;
    sActionLabel[i] = nullptr;
    sActionUntil[i] = 0;
  }
  for (int i = 0; i < P4_ROWS; ++i) {
    sRow[i] = P4Row{};
    sRowVal[i][0] = '\0';
  }
  sToast = sToastLabel = sEditBadge = nullptr;
  sPairModal = sPairStatusName = sPairStatusMac = sPairNoDevices = nullptr;
  sPairTrigger = sPairTriggerLabel = nullptr;
  for (int i = 0; i < 6; ++i) {
    sPairRow[i] = nullptr;
    sPairRowName[i] = nullptr;
    sPairRowMeta[i] = nullptr;
    sPairRowRssi[i] = nullptr;
    sPairRowMacBuf[i][0] = '\0';
    sPairRowNameBuf[i][0] = '\0';
  }
  // Lock/edit state is intentionally preserved here: build() calls teardown()
  // while rebuilding Page 4, and an active unlock must not be lost on rebuild.
  // resetForLeave()/p4Action()/sgSetPage() clear it explicitly.
  sToastUntil = 0;
  sUnlockClickGuardUntil = 0;
  sLastP4TapMs = 0;
  sSelRow = 0xFF;
  sFactoryArmed = false;
  sFactoryArmedAt = 0;
}

static const char *p4ActionLabel(int i) {
  if (sgLanguage == SG_LANG_THAI) {
    static const char *const t[4] = {
      "ล้าง TPS", "รีเซ็ต", "บันทึก", "TUNE"
    };
    return t[i];
  }
  static const char *const e[4] = {
    "RESET TPS", "FACTORY RST", "SAVE & EXIT", "TUNE"
  };
  return e[i];
}

static lv_color_t p4ActionColor(int i) {
  if (i == 0) return sgThemeV3::amber();
  if (i == 1) return sgThemeV3::red();
  if (i == 3) return sgThemeV3::cyan();
  return sgThemeV3::green();
}

static const char *p4RowTitle(int i) {
  if (sgLanguage == SG_LANG_THAI) {
    static const char *const t[8] = {
      "1. ภาษา", "2. ความสว่าง", "3. โทนสีจอ", "4. ความเร็วเนียน",
      "5. เชื้อเพลิง", "6. เตือนความร้อน", "7. เตือน AFR", "8. ล็อกหน้าหลัก"
    };
    return t[i];
  }
  static const char *const e[8] = {
    "1. LANGUAGE", "2. BRIGHTNESS", "3. COLOR THEME", "4. SMOOTH LEVEL",
    "5. FUEL TYPE", "6. ECT ALERT", "7. AFR ALERT", "8. PAGE LOCK"
  };
  return e[i];
}

static const lv_font_t *p4ValueFontFor(const char *txt) {
  if (sgLanguage == SG_LANG_THAI && txt && (uint8_t)txt[0] >= 0x80) return &sg_font_thai_14;
  return &lv_font_montserrat_14;
}

static bool p4TextHasNonAscii(const char *txt) {
  if (!txt) return false;
  for (const char *p = txt; *p; ++p) {
    if ((uint8_t)*p >= 0x80) return true;
  }
  return false;
}

// Thai font has no ASCII glyphs, so ASCII-only labels must stay on Montserrat.
// Thai/non-ASCII text always uses the Thai font.
static const lv_font_t *p4FontForText(const char *txt, const lv_font_t *asciiFont) {
  return p4TextHasNonAscii(txt) ? &sg_font_thai_14 : asciiFont;
}

/* sg_font_thai_14 has no ASCII glyphs (only U+0020/U+002D in glyph_dsc), so
   English/ASCII titles must run on Montserrat 14; a Thai title (any byte
   >= 0x80) stays on the Thai font. */
static const lv_font_t *p4TitleFont(const char *txt) {
  if (sgLanguage == SG_LANG_THAI && p4TextHasNonAscii(txt)) return &sg_font_thai_14;
  return &lv_font_montserrat_14;
}

static void p4ApplyActionFonts() {
  for (int i = 0; i < 4; ++i) {
    if (!sActionLabel[i]) continue;
    const char *txt = lv_label_get_text(sActionLabel[i]);
    // 4th action is ASCII-only; Thai text on any button still uses Thai font.
    const lv_font_t *ff = p4FontForText(txt, &lv_font_montserrat_10);
    lv_obj_set_style_text_font(sActionLabel[i], ff, LV_PART_MAIN);
  }
}

static const char *p4LanguageText() {
  return (sgLanguage == SG_LANG_THAI) ? "ไทย" : "EN";
}

static const char *p4BrightnessText() {
  if (sgBrightnessMode == 0) return sgLanguageThai() ? "อัตโนมัติ" : "AUTO";
  static char b[8];
  snprintf(b, sizeof(b), "%u", (unsigned)sgBrightnessMode);
  return b;
}

static const char *p4ThemeText() {
  switch (sgThemeMode) {
    case 0: return sgLanguageThai() ? "อัตโนมัติ" : "AUTO";
    case 1: return sgLanguageThai() ? "มืด" : "NIGHT";
    case 2: return sgLanguageThai() ? "สว่าง" : "DAY";
    case 3: return sgLanguageThai() ? "เรซ" : "RACING";
    case 4: return sgLanguageThai() ? "นีออน" : "NEON";
    case 5: return "HRC";
    default: return sgLanguageThai() ? "นีออน" : "NEON";
  }
}

static const char *p4LockText() {
  if (sgPageLockEnabled) return sgLanguageThai() ? "เปิด" : "ON";
  return sgLanguageThai() ? "ปิด" : "OFF";
}

static const char *p4FuelText() {
  if (sgFuel91) return "91";
  if (sgFuelType == SG_FUEL_E20) return "E20";
  if (sgFuelType == SG_FUEL_E85) return "E85";
  return "95";
}

static const char *p4SmoothText(uint8_t v) {
  switch (v) {
    case 0: return "OFF";
    case 1: return "LOW";
    case 2: return "MID";
    default: return "HIGH";
  }
}

static void p4CycleSetting(int idx);
static void p4Action(int idx);
inline void update();

static void p4ShowToast(const char *txt, lv_color_t bg, lv_color_t fg, uint32_t ms) {
  if (!sToast || !sToastLabel) return;
  lv_label_set_text(sToastLabel, txt ? txt : "");
  lv_obj_set_style_text_font(sToastLabel,
      p4FontForText(txt, &lv_font_montserrat_12), LV_PART_MAIN);
  lv_obj_set_style_text_color(sToastLabel, fg, LV_PART_MAIN);
  lv_obj_center(sToastLabel);
  lv_obj_set_style_bg_color(sToast, bg, LV_PART_MAIN);
  sToastUntil = millis() + ms;
  lv_obj_clear_flag(sToast, LV_OBJ_FLAG_HIDDEN);
}

static void p4HideToast() {
  sToastUntil = 0;
  if (sToast) lv_obj_add_flag(sToast, LV_OBJ_FLAG_HIDDEN);
}

static void p4UpdateToast() {
  if (sToastUntil && (int32_t)(millis() - sToastUntil) >= 0) p4HideToast();
}

static void p4ShowLockHint() {
  p4ShowToast(sgLanguage == SG_LANG_THAI ? "กดค้าง 2 วิ เพื่อปลดล็อก" : "HOLD 2s TO UNLOCK",
              sgThemeV3::card(), sgThemeV3::red(), 1400);
}

static void p4ShowUnlockHint() {
  p4ShowToast(sgLanguage == SG_LANG_THAI ? "โหมดแก้ไข" : "EDIT MODE",
              sgThemeV3::red(), sgThemeV3::text(), 1800);
}

inline bool isUnlocked() { return sUnlocked; }

inline void unlockByTouch() {
  Serial.printf("[P4-LOCK] unlockByTouch prevUnlocked=%d prevEdit=%d\n",
                sUnlocked ? 1 : 0, sPage4EditMode ? 1 : 0);
  if (sUnlocked) {
    sPage4EditMode = true;
    Serial.printf("[P4-LOCK] unlockByTouch already unlocked edit=true\n");
    return;
  }
  sUnlocked = true;
  sPage4EditMode = true;
  Serial.printf("[P4-LOCK] unlockByTouch unlocked=true edit=true\n");
  sUnlockClickGuardUntil = millis() + 400UL;
  sLastP4TapMs = 0;
  if (sEditBadge) {
    lv_obj_clear_flag(sEditBadge, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(sEditBadge, sgThemeV3::red(), LV_PART_MAIN);
    lv_obj_set_style_border_color(sEditBadge, sgThemeV3::accent(), LV_PART_MAIN);
  }
  p4ShowUnlockHint();
}

inline void resetForLeave() {
  if (sgPage == SG_PAGE_SETTING) {
    Serial.printf("[P4-LOCK] reset reason=SETTING_EXIT page=%d unlocked=%d edit=%d\n",
                  (int)sgPage, sgPage4V2::isUnlocked() ? 1 : 0, sPage4EditMode ? 1 : 0);
    sUnlocked = false;
    sPage4EditMode = false;
    sUnlockClickGuardUntil = 0;
    sLastP4TapMs = 0;
    if (sEditBadge) lv_obj_add_flag(sEditBadge, LV_OBJ_FLAG_HIDDEN);
    p4HideToast();
  } else if (sRoot != nullptr || sgPage4V2::isUnlocked() || sPage4EditMode) {
    Serial.printf("[P4-LOCK] reset reason=LEAVE_PAGE page=%d unlocked=%d edit=%d\n",
                  (int)sgPage, sgPage4V2::isUnlocked() ? 1 : 0, sPage4EditMode ? 1 : 0);
    sUnlocked = false;
    sPage4EditMode = false;
    teardown();
  }
}

static bool p4TapAllowed(uint32_t now) {
  if (sUnlockClickGuardUntil) {
    if ((int32_t)(now - sUnlockClickGuardUntil) < 0) {
      sUnlockClickGuardUntil = 0;
      return false;
    }
    sUnlockClickGuardUntil = 0;
  }
  if ((int32_t)(now - sLastP4TapMs) < 180) return false;
  sLastP4TapMs = now;
  return true;
}

static void sOnRowClick(lv_event_t *event) {
  const int i = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(event));
  if (i < 0 || i >= P4_ROWS) return;
  if (!p4TapAllowed(millis())) return;
  if (!sUnlocked) {
    p4ShowLockHint();
    update();
    return;
  }
  sSelRow = (uint8_t)i;
  p4CycleSetting(i);
  update();
}

static void sOnActionClick(lv_event_t *event) {
  const int i = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(event));
  if (i < P4_ROWS || i > P4_ROWS + 3) return;
  if (!p4TapAllowed(millis())) return;
  sSelRow = (uint8_t)i;
  p4Action(i);
  update();
}

static void p4RowBuild(int i, int x, int y) {
  P4Row &r = sRow[i];
  r.cont = lv_obj_create(sRoot);
  lv_obj_add_flag(r.cont, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(r.cont, x, y);
  lv_obj_set_size(r.cont, P4_CARD_W, P4_CARD_H);
  lv_obj_set_style_bg_color(r.cont, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(r.cont, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(r.cont, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(r.cont, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(r.cont, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(r.cont, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(r.cont, 0, LV_PART_MAIN);
  lv_obj_clear_flag(r.cont, LV_OBJ_FLAG_SCROLLABLE);

  r.accent = sgThemeV3::rect(r.cont, 0, 0, 2, P4_CARD_H, sgThemeV3::dim(),
                            LV_OPA_30, 0);
  r.title = sgThemeV3::label(r.cont, p4RowTitle(i), 6, 0, 142, sgThemeV3::dim(),
                            p4TitleFont(p4RowTitle(i)));
  r.value = sgThemeV3::label(r.cont, "--", 8, 20, 138, sgThemeV3::text(),
                            &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER);

  lv_obj_set_user_data(r.cont, (void *)(intptr_t)i);
  lv_obj_add_event_cb(r.cont, sOnRowClick, LV_EVENT_CLICKED, nullptr);
}

static void p4SyncRow(int i) {
  P4Row &r = sRow[i];
  const char *val = "--";
  switch (i) {
    case 0: val = p4LanguageText(); break;
    case 1: val = p4BrightnessText(); break;
    case 2: val = p4ThemeText(); break;
    case 3: val = p4SmoothText(sgSmoothLevel); break;
    case 4: val = p4FuelText(); break;
    case 5:
      snprintf(sRowVal[i], sizeof(sRowVal[i]), "%u C", (unsigned)sgGaugeSettings.ectAlertTempC);
      val = sRowVal[i];
      break;
    case 6:
      snprintf(sRowVal[i], sizeof(sRowVal[i]), "%.1f/%.1f",
               (float)sgGaugeSettings.afrLeanAlertThres,
               (float)sgGaugeSettings.afrRichAlertThres);
      val = sRowVal[i];
      break;
    default: val = p4LockText(); break;
  }
  sgThemeV3::setText(r.title, p4RowTitle(i));
  sgThemeV3::setText(r.value, val);
}

static void p4ShowAction(int i, const char *txt, lv_color_t color, uint32_t ms) {
  if (!sActionLabel[i]) return;
  sgThemeV3::setText(sActionLabel[i], txt);
  lv_obj_set_style_text_font(sActionLabel[i],
      p4FontForText(txt, &lv_font_montserrat_10), LV_PART_MAIN);
  sgThemeV3::setTextColor(sActionLabel[i], color);
  sActionUntil[i] = millis() + ms;
}

static void p4RefreshActionLabels() {
  const uint32_t now = millis();
  for (int i = 0; i < 4; ++i) {
    if (sActionUntil[i] && (int32_t)(now - sActionUntil[i]) >= 0) {
      sActionUntil[i] = 0;
      sgThemeV3::setText(sActionLabel[i], p4ActionLabel(i));
      sgThemeV3::setTextColor(sActionLabel[i], p4ActionColor(i));
    }
  }
}

static void p4ApplyTheme() {
  if (!sRoot) return;
  lv_obj_set_style_bg_color(sRoot, sgThemeV3::bg(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sRoot, LV_OPA_COVER, LV_PART_MAIN);
  for (int i = 0; i < P4_ROWS; ++i) {
    if (sRow[i].cont) {
      lv_obj_set_style_bg_opa(sRow[i].cont, LV_OPA_COVER, LV_PART_MAIN);
      lv_obj_set_style_bg_color(sRow[i].cont, sgThemeV3::card(), LV_PART_MAIN);
    }
  }
  for (int i = 0; i < 4; ++i) {
    if (sActionBtn[i]) {
      lv_obj_set_style_bg_opa(sActionBtn[i], LV_OPA_COVER, LV_PART_MAIN);
      lv_obj_set_style_bg_color(sActionBtn[i], sgThemeV3::card(), LV_PART_MAIN);
    }
  }
}

static void p4RefreshPairList();
static void p4BuildPairModal(lv_obj_t *root);
static void p4OpenPairModal();
static void p4ClosePairModal();
static void p4PairRowTap(lv_event_t *event);
static void p4PairUnpair(lv_event_t *event);
static void p4PairScan(lv_event_t *event);
static void p4PairClose(lv_event_t *event);
static void p4OnPairTrigger(lv_event_t *event);

static lv_obj_t *p4MakePairButton(lv_obj_t *parent, int x, int y, int w, int h,
                                 const char *txt, lv_color_t color,
                                 lv_event_cb_t cb) {
  lv_obj_t *b = lv_btn_create(parent);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_bg_color(b, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(b, 1, LV_PART_MAIN);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_color(b, color, LV_PART_MAIN);
  lv_obj_set_style_radius(b, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(b, 0, LV_PART_MAIN);
  lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *l = lv_label_create(b);
  lv_label_set_text(l, txt ? txt : "");
  lv_obj_set_style_text_font(l, &lv_font_montserrat_10, LV_PART_MAIN);
  lv_obj_set_style_text_color(l, color, LV_PART_MAIN);
  lv_obj_center(l);
  if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  return b;
}

static void p4RefreshPairList() {
  if (!sPairModal) return;

  uint8_t n = 0;
  const SgBleScanEntry *list = sgBleGetScanList(&n);
  for (int i = 0; i < 6; ++i) {
    if (!sPairRow[i]) continue;
    const bool show = (i < (int)n);
    if (show) {
      const SgBleScanEntry &e = list[i];
      strncpy(sPairRowMacBuf[i], e.mac, sizeof(sPairRowMacBuf[i]) - 1);
      sPairRowMacBuf[i][sizeof(sPairRowMacBuf[i]) - 1] = '\0';
      strncpy(sPairRowNameBuf[i], e.name, sizeof(sPairRowNameBuf[i]) - 1);
      sPairRowNameBuf[i][sizeof(sPairRowNameBuf[i]) - 1] = '\0';
      sgThemeV3::setText(sPairRowName[i], e.name);
      sgThemeV3::setText(sPairRowMeta[i], e.mac);
      if (sgBleBoundValid && strcmp(e.mac, sgBleBoundMac) == 0) {
        sgThemeV3::setText(sPairRowRssi[i], "OK");
        sgThemeV3::setTextColor(sPairRowRssi[i], sgThemeV3::green());
      } else {
        char rssi[16];
        snprintf(rssi, sizeof(rssi), "%d dBm", (int)e.rssi);
        sgThemeV3::setText(sPairRowRssi[i], rssi);
        sgThemeV3::setTextColor(sPairRowRssi[i], sgThemeV3::dim());
      }
    }
    if (show) lv_obj_clear_flag(sPairRow[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(sPairRow[i], LV_OBJ_FLAG_HIDDEN);
  }

  const bool empty = (n == 0);
  if (sPairNoDevices) {
    if (empty) lv_obj_clear_flag(sPairNoDevices, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(sPairNoDevices, LV_OBJ_FLAG_HIDDEN);
  }

  if (sPairStatusName && sPairStatusMac) {
    if (sgBleBoundValid) {
      sgThemeV3::setText(sPairStatusName, sgBleBoundName[0] ? sgBleBoundName : "SUN-DIAG-??????");
      sgThemeV3::setText(sPairStatusMac, sgBleBoundMac);
      sgThemeV3::setTextColor(sPairStatusName, sgThemeV3::green());
      sgThemeV3::setTextColor(sPairStatusMac, sgThemeV3::text());
    } else {
      sgThemeV3::setText(sPairStatusName, "NOT BOUND");
      sgThemeV3::setText(sPairStatusMac, "-");
      sgThemeV3::setTextColor(sPairStatusName, sgThemeV3::red());
      sgThemeV3::setTextColor(sPairStatusMac, sgThemeV3::dim());
    }
  }
}

static void p4PairRowTap(lv_event_t *event) {
  const int i = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(event));
  if (i < 0 || i >= 6) return;
  uint8_t n = 0;
  const SgBleScanEntry *list = sgBleGetScanList(&n);
  if (i >= (int)n) return;
  const SgBleScanEntry &e = list[i];
  if (sgBleBindDevice(e.mac, e.name)) {
    p4ShowToast("BOUND", sgThemeV3::card(), sgThemeV3::green(), 1500);
  } else {
    p4ShowToast("BIND FAILED", sgThemeV3::card(), sgThemeV3::red(), 1800);
  }
  p4RefreshPairList();
}

static void p4PairUnpair(lv_event_t *event) {
  (void)event;
  if (sgBleUnbind()) p4ShowToast("UNPAIRED", sgThemeV3::card(), sgThemeV3::amber(), 1500);
  else p4ShowToast("UNPAIR FAILED", sgThemeV3::card(), sgThemeV3::red(), 1800);
  p4RefreshPairList();
}

static void p4PairScan(lv_event_t *event) {
  (void)event;
  sgBleStartPairScan();
  p4RefreshPairList();
  p4ShowToast("SCANNING...", sgThemeV3::card(), sgThemeV3::cyan(), 1200);
}

static void p4PairClose(lv_event_t *event) {
  (void)event;
  p4ClosePairModal();
}

static void p4ClosePairModal() {
  if (sPairModal) lv_obj_add_flag(sPairModal, LV_OBJ_FLAG_HIDDEN);
  sgBleStopPairScan();
}

static void p4OpenPairModal() {
  if (!sRoot) return;
  if (!sPairModal) p4BuildPairModal(sRoot);
  lv_obj_clear_flag(sPairModal, LV_OBJ_FLAG_HIDDEN);
  p4RefreshPairList();
  sgBleStartPairScan();
}

static void p4OnPairTrigger(lv_event_t *event) {
  (void)event;
  if (!p4TapAllowed(millis())) return;
  if (!sUnlocked) {
    p4ShowLockHint();
    return;
  }
  if (sPairModal && !lv_obj_has_flag(sPairModal, LV_OBJ_FLAG_HIDDEN))
    p4ClosePairModal();
  else
    p4OpenPairModal();
}

static void p4BuildPairModal(lv_obj_t *root) {
  if (sPairModal || !root) return;

  sPairModal = lv_obj_create(root);
  lv_obj_set_pos(sPairModal, 0, 0);
  lv_obj_set_size(sPairModal, 320, 240);
  lv_obj_set_style_bg_color(sPairModal, lv_color_hex(0x000000), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sPairModal, LV_OPA_80, LV_PART_MAIN);
  lv_obj_set_style_border_width(sPairModal, 0, LV_PART_MAIN);
  lv_obj_set_style_radius(sPairModal, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(sPairModal, 0, LV_PART_MAIN);
  lv_obj_clear_flag(sPairModal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(sPairModal, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(sPairModal, LV_OBJ_FLAG_HIDDEN);

  lv_obj_t *card = sgThemeV3::rect(sPairModal, 6, 6, 308, 228, sgThemeV3::card(),
                                  LV_OPA_COVER, 4);

  sgThemeV3::label(card, "BLE PAIR", 12, 8, 240, sgThemeV3::text(),
                   &lv_font_montserrat_14);
  p4MakePairButton(card, 278, 8, 22, 20, "X", sgThemeV3::dim(), p4PairClose);

  sPairStatusName = sgThemeV3::label(card, "NOT BOUND", 12, 32, 296,
                                    sgThemeV3::red(), &lv_font_montserrat_12);
  sPairStatusMac = sgThemeV3::label(card, "-", 12, 50, 296, sgThemeV3::dim(),
                                   &lv_font_montserrat_10);

  lv_obj_t *listBox = lv_obj_create(card);
  lv_obj_clear_flag(listBox, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(listBox, 10, 70);
  lv_obj_set_size(listBox, 300, 132);
  lv_obj_set_style_bg_opa(listBox, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(listBox, 0, LV_PART_MAIN);
  lv_obj_set_style_radius(listBox, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(listBox, 0, LV_PART_MAIN);

  for (int i = 0; i < 6; ++i) {
    sPairRow[i] = lv_obj_create(listBox);
    lv_obj_set_pos(sPairRow[i], 0, i * 21);
    lv_obj_set_size(sPairRow[i], 296, 19);
    lv_obj_set_style_bg_color(sPairRow[i], sgThemeV3::cardSub(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sPairRow[i], LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(sPairRow[i], 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(sPairRow[i], sgThemeV3::border(), LV_PART_MAIN);
    lv_obj_set_style_border_opa(sPairRow[i], LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(sPairRow[i], 2, LV_PART_MAIN);
    lv_obj_set_style_pad_all(sPairRow[i], 0, LV_PART_MAIN);
    lv_obj_clear_flag(sPairRow[i], LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(sPairRow[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_user_data(sPairRow[i], (void *)(intptr_t)i);
    lv_obj_add_event_cb(sPairRow[i], p4PairRowTap, LV_EVENT_CLICKED, nullptr);

    sPairRowName[i] = sgThemeV3::label(sPairRow[i], "", 4, 2, 160,
                                       sgThemeV3::text(), &lv_font_montserrat_10);
    sPairRowMeta[i] = sgThemeV3::label(sPairRow[i], "", 166, 2, 104,
                                       sgThemeV3::dim(), &lv_font_montserrat_10);
    sPairRowRssi[i] = sgThemeV3::label(sPairRow[i], "", 272, 2, 20,
                                       sgThemeV3::dim(), &lv_font_montserrat_10,
                                       LV_TEXT_ALIGN_RIGHT);
  }

  sPairNoDevices = sgThemeV3::label(listBox, "NO SUN-DIAG DEVICES\nTAP SCAN TO RETRY",
                                    0, 40, 296, sgThemeV3::dim(),
                                    &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);

  p4MakePairButton(card, 10, 206, 110, 24, "UNPAIR", sgThemeV3::red(), p4PairUnpair);
  p4MakePairButton(card, 124, 206, 88, 24, "SCAN", sgThemeV3::cyan(), p4PairScan);
  p4MakePairButton(card, 216, 206, 94, 24, "CLOSE", sgThemeV3::dim(), p4PairClose);

  p4RefreshPairList();
}

static void p4Action(int idx) {
  // TUNE shortcut: always go to Page 6 AF LOG, even before unlock.
  if (idx == P4_ROWS + 3) {
    sgRequestPage(SG_PAGE_AFLOG);
    sgUiInvalidate();
    return;
  }
  if (!sUnlocked && idx >= 0 && idx < P4_ROWS + 4) {
    p4ShowLockHint();
    return;
  }
  if (idx == P4_ROWS) {
    bool ok = false;
    if (sgPrefs.begin(sgPage1V2::V2_NVS_NS, false)) {
      sgPrefs.remove(sgPage1V2::V2_NVS_MIN);
      sgPrefs.remove(sgPage1V2::V2_NVS_MAX);
      sgPrefs.end();
      ok = true;
    }
    sgPage1V2::reloadCalibration();
    p4ShowAction(0, ok ? (sgLanguageThai() ? "ล้าง TPS แล้ว" : "TPS CLEARED!")
                      : (sgLanguageThai() ? "ล้างไม่สำเร็จ" : "RESET FAIL"),
                 ok ? sgThemeV3::green() : sgThemeV3::red(), 1500);
  } else if (idx == P4_ROWS + 1) {
    const uint32_t now = millis();
    if (!sFactoryArmed || (int32_t)(now - sFactoryArmedAt) > 1500) {
      sFactoryArmed = true;
      sFactoryArmedAt = now;
      p4ShowAction(1, sgLanguageThai() ? "แตะอีกครั้ง!" : "TAP AGAIN!", sgThemeV3::yellow(), 1500);
    } else {
      sFactoryArmed = false;
      if (sgFactoryResetAllSettings()) {
        sgGaugeSettings.ectAlertTempC = 105;
        sgGaugeSettings.afrLeanAlertThres = 15.5f;
        sgGaugeSettings.afrRichAlertThres = 11.5f;
        sgSettingsSaveUserSettings();
        p4ShowAction(1, sgLanguageThai() ? "รีเซ็ตแล้ว!" : "RESET OK!", sgThemeV3::green(), 2000);
      } else {
        p4ShowAction(1, sgLanguageThai() ? "รีเซ็ตไม่สำเร็จ" : "RESET FAIL", sgThemeV3::red(), 1500);
      }
    }
  } else if (idx == P4_ROWS + 2) {
    Serial.printf("[P4-SAVE] SAVE_AND_EXIT flush before exit unlocked=%d edit=%d\n",
                  sgPage4V2::isUnlocked() ? 1 : 0, sPage4EditMode ? 1 : 0);
    sgSettingsQueueSave();
    sgSettingsFlushTask(true);
    Serial.printf("[P4-SAVE] SAVE_AND_EXIT NVS flushed unlocked=%d edit=%d\n",
                  sgPage4V2::isUnlocked() ? 1 : 0, sPage4EditMode ? 1 : 0);
    sUnlocked = false;
    if (sEditBadge) lv_obj_add_flag(sEditBadge, LV_OBJ_FLAG_HIDDEN);
    p4HideToast();
    sPage4EditMode = false;
    sgRequestPage(SG_PAGE_GAUGE);
    sgUiInvalidate();
  } else if (idx == P4_ROWS + 3) {
    // Slot 4: TUNE shortcut to AF LOG (see p4Action above).
    return;
  }
}

static void p4CycleSetting(int idx) {
  if (!sUnlocked) {
    p4ShowLockHint();
    return;
  }
  switch (idx) {
    case 0:
      sgLanguage = (sgLanguage == SG_LANG_ENGLISH) ? SG_LANG_THAI : SG_LANG_ENGLISH;
      sgSettingsQueueSave();
      break;
    case 1:
      sgBrightnessMode = (uint8_t)((sgBrightnessMode + 1U) % 6U);
      sgSettingsQueueSave();
      break;
    case 2:
      sgThemeMode = (uint8_t)((sgThemeMode + 1U) % 6U);
      sgSettingsQueueSave();
      break;
    case 3:
      sgSmoothLevel = (uint8_t)((sgSmoothLevel + 1U) % SG_SMOOTH_COUNT);
      sgSettingsQueueSave();
      break;
    case 4: {
      uint8_t cur = sgFuel91 ? 2 : (sgFuelType == SG_FUEL_E20 ? 1 : (sgFuelType == SG_FUEL_E85 ? 3 : 0));
      cur = (uint8_t)((cur + 1U) % 4U);
      if (cur == 0) { sgFuel91 = false; sgFuelType = SG_FUEL_95; }
      else if (cur == 1) { sgFuel91 = false; sgFuelType = SG_FUEL_E20; }
      else if (cur == 2) { sgFuel91 = true; sgFuelType = SG_FUEL_95; }
      else { sgFuel91 = false; sgFuelType = SG_FUEL_E85; }
      sgSettingsQueueSave();
      break;
    }
    case 5: {
      static const uint16_t ect[6] = {90, 95, 100, 105, 110, 115};
      const uint16_t v = sgGaugeSettings.ectAlertTempC;
      uint8_t foundIdx = 0;
      for (uint8_t i = 0; i < 6; ++i) {
        if (v == ect[i]) { foundIdx = (uint8_t)((i + 1U) % 6U); break; }
      }
      sgGaugeSettings.ectAlertTempC = ect[foundIdx];
      sgSettingsQueueSave();
      break;
    }
    case 6: {
      static const struct { float lean; float rich; } afr[4] = {
        {15.5f, 11.5f}, {15.0f, 12.0f}, {14.7f, 12.5f}, {16.0f, 11.0f}
      };
      const float lean = sgGaugeSettings.afrLeanAlertThres;
      const float rich = sgGaugeSettings.afrRichAlertThres;
      uint8_t foundIdx = 0;
      for (uint8_t i = 0; i < 4; ++i) {
        if (fabsf(lean - afr[i].lean) < 0.05f && fabsf(rich - afr[i].rich) < 0.05f) {
          foundIdx = (uint8_t)((i + 1U) % 4U);
          break;
        }
      }
      sgGaugeSettings.afrLeanAlertThres = afr[foundIdx].lean;
      sgGaugeSettings.afrRichAlertThres = afr[foundIdx].rich;
      sgSettingsQueueSave();
      break;
    }
    case 7:
      sgPageLockEnabled = !sgPageLockEnabled;
      // เขียนคีย์เดียวทันทีจากการกระทำชัดเจนของผู้ใช้ (ไม่แก้ไขค่าอื่น) เพื่อ
      // ให้ sgSettingsSavePageLock มีผู้เรียกจริงและตั้งค่าล็อกใช้ได้ทันที
      sgSettingsSavePageLock();
      break;
    default:
      break;
  }
}

inline void build(lv_obj_t *root) {
  teardown();
  // Rebuild transient UI state, but preserve sUnlocked/sPage4EditMode so a
  // theme/UI rebuild cannot drop an active edit session.
  sActionUntil[0] = 0;
  sActionUntil[1] = 0;
  sActionUntil[2] = 0;
  sActionUntil[3] = 0;
  sUnlockClickGuardUntil = 0;
  sLastP4TapMs = 0;
  sFactoryArmed = false;
  sFactoryArmedAt = 0;
  sSelRow = 0;
  sRoot = root;
  sgSanitizeGaugeSettingsDefaults();

  sgThemeV3::refresh();
  sBuiltBg = sgThemeV3::bg().full;
  lv_obj_set_style_bg_color(root, sgThemeV3::bg(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  // Opaque root surface only - no bitmap backdrop (assets removed to save flash).

  for (int i = 0; i < P4_ROWS; ++i) {
    const int col = i & 1;
    const int row = i >> 1;
    p4RowBuild(i, col == 0 ? 3 : 163, P4_ROW_Y[row]);
  }

  for (int i = 0; i < 4; ++i) {
    lv_obj_t *a = lv_btn_create(root);
    lv_obj_set_pos(a, 6 + i * 78, P4_ACTION_Y);
    lv_obj_set_size(a, P4_ACTION_W, P4_ACTION_H);
    lv_obj_set_style_bg_color(a, sgThemeV3::card(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(a, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(a, 1, LV_PART_MAIN);
    lv_obj_set_style_border_opa(a, LV_OPA_COVER, LV_PART_MAIN);
    const lv_color_t color = p4ActionColor(i);
    lv_obj_set_style_border_color(a, color, LV_PART_MAIN);
    lv_obj_set_style_radius(a, 3, LV_PART_MAIN);
    lv_obj_set_style_pad_all(a, 0, LV_PART_MAIN);
    lv_obj_clear_flag(a, LV_OBJ_FLAG_SCROLLABLE);
    sgThemeV3::rect(a, 0, 0, 3, P4_ACTION_H, color, LV_OPA_COVER, 0);

    lv_obj_t *al = lv_label_create(a);
    sActionLabel[i] = al;
    lv_label_set_text(al, p4ActionLabel(i));
    lv_obj_set_style_text_color(al, color, LV_PART_MAIN);
    // All four actions run on Montserrat 10 so the labels fit the 74px buttons.
    lv_obj_set_style_text_font(al, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_center(al);

    sActionBtn[i] = a;
    // Slot 4 (TUNE) is enabled and navigates to AF LOG.
    lv_obj_set_user_data(a, (void *)(intptr_t)(P4_ROWS + i));
    lv_obj_add_event_cb(a, sOnActionClick, LV_EVENT_CLICKED, nullptr);
  }

  sEditBadge = lv_obj_create(root);
  lv_obj_clear_flag(sEditBadge, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(sEditBadge, 108, 168);
  lv_obj_set_size(sEditBadge, 34, 14);
  lv_obj_set_style_bg_color(sEditBadge, sgThemeV3::red(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sEditBadge, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(sEditBadge, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(sEditBadge, sgThemeV3::accent(), LV_PART_MAIN);
  lv_obj_set_style_radius(sEditBadge, 8, LV_PART_MAIN);
  lv_obj_set_style_pad_all(sEditBadge, 0, LV_PART_MAIN);
  lv_obj_t *editLbl = lv_label_create(sEditBadge);
  lv_label_set_text(editLbl, "EDIT");
  lv_obj_set_style_text_font(editLbl, &lv_font_montserrat_10, LV_PART_MAIN);
  lv_obj_set_style_text_color(editLbl, sgThemeV3::text(), LV_PART_MAIN);
  lv_obj_center(editLbl);
  lv_obj_add_flag(sEditBadge, LV_OBJ_FLAG_HIDDEN);

  sToast = lv_obj_create(root);
  lv_obj_clear_flag(sToast, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(sToast, 6, 184);
  lv_obj_set_size(sToast, 222, 20);
  lv_obj_set_style_bg_color(sToast, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sToast, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(sToast, 1, LV_PART_MAIN);
  lv_obj_set_style_border_opa(sToast, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_color(sToast, sgThemeV3::accent(), LV_PART_MAIN);
  lv_obj_set_style_radius(sToast, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(sToast, 0, LV_PART_MAIN);
  sToastLabel = lv_label_create(sToast);
  lv_obj_set_style_text_font(sToastLabel,
      p4FontForText(sgLanguage == SG_LANG_THAI
                      ? "กดค้าง 2 วิ เพื่อปลดล็อก" : "HOLD 2s TO UNLOCK",
                    &lv_font_montserrat_12), LV_PART_MAIN);
  lv_obj_set_style_text_color(sToastLabel, sgThemeV3::red(), LV_PART_MAIN);
  lv_obj_center(sToastLabel);
  lv_obj_add_flag(sToast, LV_OBJ_FLAG_HIDDEN);

  // Compact trigger: bottom-right strip above the action row.
  sPairTrigger = lv_btn_create(root);
  lv_obj_set_pos(sPairTrigger, 234, 184);
  lv_obj_set_size(sPairTrigger, 80, 18);
  lv_obj_set_style_bg_color(sPairTrigger, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sPairTrigger, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(sPairTrigger, 1, LV_PART_MAIN);
  lv_obj_set_style_border_opa(sPairTrigger, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_color(sPairTrigger, sgThemeV3::cyan(), LV_PART_MAIN);
  lv_obj_set_style_radius(sPairTrigger, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(sPairTrigger, 0, LV_PART_MAIN);
  lv_obj_clear_flag(sPairTrigger, LV_OBJ_FLAG_SCROLLABLE);
  sPairTriggerLabel = lv_label_create(sPairTrigger);
  lv_label_set_text(sPairTriggerLabel, "BLE PAIR");
  lv_obj_set_style_text_font(sPairTriggerLabel, &lv_font_montserrat_10, LV_PART_MAIN);
  lv_obj_set_style_text_color(sPairTriggerLabel, sgThemeV3::cyan(), LV_PART_MAIN);
  lv_obj_center(sPairTriggerLabel);
  lv_obj_add_event_cb(sPairTrigger, p4OnPairTrigger, LV_EVENT_CLICKED, nullptr);

  p4BuildPairModal(root);

  lv_obj_add_event_cb(sRoot, sgSwipeHandler, LV_EVENT_GESTURE, nullptr);

  // Preserve sUnlocked/sPage4EditMode across rebuilds, then refresh the badge
  // immediately so a rebuild cannot leave the screen showing the locked state.
  update();
}

inline void update() {
  if (!sRoot) return;
  p4UpdateToast();
  if (sEditBadge && !sUnlocked) lv_obj_add_flag(sEditBadge, LV_OBJ_FLAG_HIDDEN);

  sgThemeV3::refresh();
  if (sgThemeV3::paletteChanged()) {
    sgUiInvalidate();
    return;
  }
  if (sBuiltBg != sgThemeV3::bg().full) {
    sgUiInvalidate();
    return;
  }
  p4RefreshActionLabels();
  for (int i = 0; i < 4; ++i) {
    if (sActionUntil[i] == 0) {
      sgThemeV3::setText(sActionLabel[i], p4ActionLabel(i));
      sgThemeV3::setTextColor(sActionLabel[i], p4ActionColor(i));
    }
  }

  for (int i = 0; i < P4_ROWS; ++i) {
    p4SyncRow(i);
    const char *txt = lv_label_get_text(sRow[i].value);
    lv_obj_set_style_text_font(sRow[i].value, p4ValueFontFor(txt), LV_PART_MAIN);
    lv_obj_set_style_text_font(sRow[i].title, p4TitleFont(p4RowTitle(i)), LV_PART_MAIN);
  }
  p4ApplyActionFonts();
  p4ApplyTheme();

  if (sPairModal && !lv_obj_has_flag(sPairModal, LV_OBJ_FLAG_HIDDEN))
    p4RefreshPairList();

  const uint8_t sel = (sSelRow == 0xFF) ? 0 : sSelRow;
  for (int i = 0; i < P4_ROWS; ++i) {
    P4Row &r = sRow[i];
    const bool on = sUnlocked && (i == sel);
    lv_obj_set_style_bg_color(r.cont, sgThemeV3::card(), LV_PART_MAIN);
    lv_obj_set_style_bg_color(r.accent, on ? sgThemeV3::red() : sgThemeV3::dim(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(r.accent, on ? LV_OPA_COVER : LV_OPA_30, LV_PART_MAIN);
    sgThemeV3::setTextColor(r.title, on ? sgThemeV3::text() : sgThemeV3::dim());
    sgThemeV3::setTextColor(r.value, sgThemeV3::text());
  }

  for (int i = 0; i < 4; ++i) {
    const bool on = sUnlocked && (sel == (uint8_t)(P4_ROWS + i));
    lv_obj_set_style_border_width(sActionBtn[i], on ? 2 : 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(sActionBtn[i], on ? sgThemeV3::accent() : p4ActionColor(i), LV_PART_MAIN);
    if (sActionUntil[i] == 0) {
      sgThemeV3::setTextColor(sActionLabel[i], on ? sgThemeV3::accent() : p4ActionColor(i));
    }
  }
}

inline void onTap() {
  if (sSelRow == 0xFF) sSelRow = 0;
  else sSelRow = (uint8_t)((sSelRow + 1U) % 12U);
  if (sSelRow != P4_ROWS + 1) sFactoryArmed = false;
  update();
}

inline const char *holdPreview() {
  if (sgLanguage == SG_LANG_THAI) {
    switch (sSelRow) {
      case 8:  return "กดค้าง 0.8s: ล้าง TPS";
      case 9:  return "กดค้าง 0.8s: รีเซ็ต";
      case 10: return "กดค้าง 0.8s: บันทึก";
      case 11: return "กดค้าง 0.8s: OTA";
      default: return "กดค้าง 0.8s: แก้ไข";
    }
  }
  switch (sSelRow) {
    case 8:  return "HOLD 0.8s: RESET TPS";
    case 9:  return "HOLD 0.8s: FACTORY RST";
    case 10: return "HOLD 0.8s: SAVE & EXIT";
    case 11: return "HOLD 0.8s: OTA / WEB";
    default: return "HOLD 0.8s: EDIT / SELECT";
  }
}

// กรอบร่วมเดียวกับ Page 5: IO35 (09_SG_Input) และสัมผัส (overlay) ไม่ให้
// ทำ action แก้ไขซ้ำกันเมื่อทั้งสองถูกกดค้างซ้อนกัน
static uint32_t sPage4HoldActionMs = 0;
static const uint32_t SG_P4_HOLD_ACTION_GUARD_MS = 500UL;

static bool sgPage4HoldClaim(uint32_t now) {
  if (sPage4HoldActionMs != 0 &&
      (uint32_t)(now - sPage4HoldActionMs) < SG_P4_HOLD_ACTION_GUARD_MS) return false;
  sPage4HoldActionMs = now;
  return true;
}

inline void onLongPress() {
  if (!sgPage4HoldClaim(millis())) return;  // ถูกจดไว้จาก hold อันล่าสุด
  if (sSelRow == 0xFF) sSelRow = 0;
  if (sSelRow >= P4_ROWS) {
    if (sSelRow == P4_ROWS + 1) sFactoryArmed = false;
    p4Action(sSelRow);
  } else {
    p4CycleSetting(sSelRow);
  }
  update();
}

}  // namespace sgPage4V2
#endif  // SG_UI_V2_PAGE4

// ================= GLOBAL HOLD OVERLAY (IO35 + TOUCHSCREEN) =================
// ฟังก์ชัน SEC-06 ถูกนิยามอยู่หลัง overlay นี้ จึงต้อง declare ก่อน
namespace sgPage5V2 {
void handleHold();
const char *holdPreview();
}

namespace sgHoldOverlayV2 {

static lv_obj_t *sCard = nullptr;
static lv_obj_t *sTime = nullptr;
static lv_obj_t *sBadge = nullptr;
static lv_obj_t *sAction = nullptr;
static lv_obj_t *sBar = nullptr;
static lv_obj_t *sAccent = nullptr;
static char sTimeCache[12] = "";
static char sActionCache[40] = "";
static uint16_t sLastShownTenth = 0xFFFF;
static int32_t sLastBarVal = -1;
static int32_t sLastMode = -1;
static bool sLastVisible = false;
// ลาต่อ gestures ของสัมผัส: ครั้งเดียวต่อการกดค้าง (ป้องกัน repeat และ
// การซ้อนกับ IO35 ที่ใช้ action เดิม)
static bool sPage5TouchFired = false;
static bool sPage4TouchFired = false;

static void hideOverlay() {
  if (sLastVisible) lv_obj_add_flag(sCard, LV_OBJ_FLAG_HIDDEN);
  sLastVisible = false;
  sLastMode = -1;
  sLastShownTenth = 0xFFFF;
  sLastBarVal = -1;
}

static void build() {
  sCard = lv_obj_create(lv_layer_top());
  lv_obj_clear_flag(sCard, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(sCard, 55, 83);
  lv_obj_set_size(sCard, 210, 74);
  lv_obj_set_style_radius(sCard, 4, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sCard, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sCard, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(sCard, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(sCard, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(sCard, 0, LV_PART_MAIN);
  sAccent = sgThemeV3::rect(sCard, 0, 0, 3, 74, sgThemeV3::accent(), LV_OPA_COVER, 0);

  sTime = lv_label_create(sCard);
  lv_obj_set_pos(sTime, 10, 6);
  lv_obj_set_width(sTime, 106);
  lv_obj_set_style_text_align(sTime, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
  lv_obj_set_style_text_color(sTime, sgThemeV3::text(), LV_PART_MAIN);
  lv_obj_set_style_text_font(sTime, &lv_font_montserrat_24, LV_PART_MAIN);

  sBadge = lv_label_create(sCard);
  lv_obj_set_pos(sBadge, 120, 10);
  lv_obj_set_size(sBadge, 78, 16);
  lv_obj_set_style_text_align(sBadge, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
  lv_obj_set_style_text_font(sBadge, &lv_font_montserrat_10, LV_PART_MAIN);
  lv_obj_set_style_text_color(sBadge, sgThemeV3::red(), LV_PART_MAIN);
  lv_obj_set_style_border_width(sBadge, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(sBadge, sgThemeV3::accent(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sBadge, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sBadge, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_radius(sBadge, 4, LV_PART_MAIN);
  lv_obj_set_style_pad_left(sBadge, 4, LV_PART_MAIN);
  lv_obj_set_style_pad_right(sBadge, 4, LV_PART_MAIN);
  lv_label_set_text(sBadge, "HOLD 0.8s");

  sBar = lv_bar_create(sCard);
  lv_obj_set_pos(sBar, 12, 38);
  lv_obj_set_size(sBar, 186, 8);
  lv_bar_set_range(sBar, 0, 800);
  lv_obj_set_style_radius(sBar, 2, LV_PART_MAIN);
  lv_obj_set_style_radius(sBar, 2, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(sBar, sgThemeV3::cardSub(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sBar, LV_OPA_COVER, LV_PART_MAIN);

  sAction = lv_label_create(sCard);
  lv_obj_set_pos(sAction, 12, 50);
  lv_obj_set_width(sAction, 186);
  lv_obj_set_height(sAction, 22);
  lv_label_set_long_mode(sAction, LV_LABEL_LONG_CLIP);
  lv_obj_set_style_text_align(sAction, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  lv_obj_set_style_text_font(sAction, &lv_font_montserrat_12, LV_PART_MAIN);

  lv_obj_add_flag(sCard, LV_OBJ_FLAG_HIDDEN);
}

static void applyHoldAction(const char *preview, lv_color_t color, bool p4Locked, uint32_t holdMax) {
  if (strcmp(preview, sActionCache) != 0) {
    strncpy(sActionCache, preview, sizeof(sActionCache) - 1);
    sActionCache[sizeof(sActionCache) - 1] = '\0';
    lv_label_set_text(sAction, sActionCache);
  }
  lv_obj_set_style_text_font(sAction,
      sgPage4V2::p4FontForText(preview, &lv_font_montserrat_12), LV_PART_MAIN);
  lv_obj_set_style_text_color(sAction, color, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sAccent, color, LV_PART_MAIN);
  lv_obj_set_style_border_color(sCard, color, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sBadge, sgThemeV3::card(), LV_PART_MAIN);
  lv_obj_set_style_border_color(sBadge, color, LV_PART_MAIN);
  lv_obj_set_style_text_color(sBadge, color, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sBar, sgThemeV3::cardSub(), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sBar, color, LV_PART_INDICATOR);
  lv_bar_set_range(sBar, 0, (int32_t)holdMax);
  lv_label_set_text(sBadge, p4Locked ? "HOLD 2.0s" : "HOLD 0.8s");
}

inline void update() {
  if (!sCard) build();

  const uint32_t now = millis();
  const bool p4Locked = (sgPage == SG_PAGE_SETTING) && !sgPage4V2::isUnlocked();
  const bool touchHold = ((sgPage == SG_PAGE_SYSTEM) || (sgPage == SG_PAGE_SETTING))
      && sgTouchIsHeld;
  const bool buttonHold = sgButtonIsHeld && !p4Locked;
  const bool anyHold = p4Locked ? (sgButtonIsHeld || sgTouchIsHeld)
                               : (buttonHold || touchHold);
  const uint32_t holdMax = p4Locked ? 2000UL : 800UL;
  const uint32_t elapsed = anyHold
      ? (sgButtonIsHeld ? (now - sgButtonPressStartMs)
                        : (now - sgTouchPressStartMs))
      : 0UL;

  if (!touchHold) {
    sPage5TouchFired = false;
    sPage4TouchFired = false;
  }

  // Page 4 ที่ยังล็อก: ค้าง 2 วิ เพื่อปลดล็อกเท่านั้น (ไม่ให้ action ทับงานปลดล็อก)
  if (p4Locked && anyHold && elapsed >= 2000UL) {
    sgPage4V2::unlockByTouch();
    sPage4TouchFired = true;
    hideOverlay();
    return;
  }
  if (touchHold && sPage4TouchFired) {
    hideOverlay();
    return;
  }
  if (touchHold && sPage5TouchFired) {
    hideOverlay();  // action ถูกเรียกแล้วอย่างเดียวสำหรับ gesture นี้
    return;
  }

  // Page 5: แตะค้าง 0.8s ทำ reset/clear run แบบเดียวกับ IO35 ทั้งหมด
  // (handleHold มี guard ร่วม จึงไม่เกิดสองครั้งถ้า IO35 และสัมผัสถูกกดซ้อน)
  if (sgPage == SG_PAGE_SYSTEM && touchHold && elapsed >= 800UL && !sPage5TouchFired) {
    sPage5TouchFired = true;
    sgPage5V2::handleHold();
    hideOverlay();
    return;
  }

  // Page 4 ที่ปลดล็อกแล้ว: แตะค้าง 0.8s ทำงานบนแถวที่เลือก (เหมือน IO35)
  if (sgPage == SG_PAGE_SETTING && !p4Locked && touchHold && elapsed >= 800UL
      && !sPage4TouchFired) {
    sPage4TouchFired = true;
    sgPage4V2::onLongPress();
    hideOverlay();
    return;
  }

  const bool shouldShow = anyHold && elapsed >= 200UL;
  if (!shouldShow) {
    if (sLastVisible) {
      lv_obj_add_flag(sCard, LV_OBJ_FLAG_HIDDEN);
      sLastVisible = false;
      sLastMode = -1;
      sLastShownTenth = 0xFFFF;
      sLastBarVal = -1;
    }
    return;
  }

  if (!sLastVisible) {
    lv_obj_clear_flag(sCard, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(sCard);
    sLastVisible = true;
    sLastMode = -1;
    sLastShownTenth = 0xFFFF;
    sLastBarVal = -1;
  }

  const char *preview = "";
  lv_color_t color = sgThemeV3::cyan();
  bool dtcClearReady = false;

  if (p4Locked) {
    preview = sgLanguage == SG_LANG_THAI ? "ปลดล็อกตั้งค่า" : "UNLOCK SETTINGS";
    color = sgThemeV3::yellow();
  } else {
    switch (sgPage) {
      case SG_PAGE_GAUGE:
        preview = sgPage1V2::calibrationActive() ? "CLOSE CALIBRATION" : "TPS CALIBRATION";
        color = sgThemeV3::yellow();
        break;
      case SG_PAGE_DATA:
        preview = "NEXT BRIGHTNESS";
        color = sgThemeV3::dim();
        break;
      case SG_PAGE_DTC:
        dtcClearReady = sgDtc.readOk && sgDtc.count > 0 && !sgDtc.clearUsedThisIgnition;
        preview = "READ / CLEAR DTC";
        color = dtcClearReady ? sgThemeV3::red() : sgThemeV3::yellow();
        break;
      case SG_PAGE_SETTING:
        if (p4Locked) {
          preview = sgLanguage == SG_LANG_THAI ? "ปลดล็อกตั้งค่า" : "UNLOCK SETTINGS";
          color = sgThemeV3::yellow();
        } else {
          preview = sgPage4V2::holdPreview();
          color = sgThemeV3::green();
        }
        break;
      case SG_PAGE_SYSTEM:
        preview = sgTouchIsHeld ? sgPage5V2::holdPreview() : "RESET / CLEAR RUN";
        color = sgTouchIsHeld ? sgThemeV3::red() : sgThemeV3::amber();
        break;
      case SG_PAGE_AFLOG:
        preview = "SWITCH AFR/IGN/INJ";
        color = sgThemeV3::cyan();
        break;
      default:
        if (sLastVisible) {
          lv_obj_add_flag(sCard, LV_OBJ_FLAG_HIDDEN);
          sLastVisible = false;
          sLastMode = -1;
          sLastShownTenth = 0xFFFF;
          sLastBarVal = -1;
        }
        return;
    }
  }

  const int mode = p4Locked ? 1000000
      : ((int)sgPage * 1000000
         + (sgPage == SG_PAGE_GAUGE && sgPage1V2::calibrationActive() ? 100000 : 0)
         + (sgPage == SG_PAGE_DTC && dtcClearReady ? 100000 : 0));
  const bool modeChanged = (sLastMode != mode);

  if (modeChanged || strcmp(preview, sActionCache) != 0) {
    applyHoldAction(preview, color, p4Locked, holdMax);
  }

  const uint16_t tenths = (uint16_t)(elapsed / 100UL);
  const int32_t barVal = elapsed > holdMax
      ? (int32_t)holdMax
      : (int32_t)((elapsed / 100UL) * 100UL);
  if (sLastShownTenth != tenths) {
    char timeText[12];
    snprintf(timeText, sizeof(timeText), "%.1fs", elapsed / 1000.0f);
    if (strcmp(timeText, sTimeCache) != 0) {
      strncpy(sTimeCache, timeText, sizeof(sTimeCache) - 1);
      sTimeCache[sizeof(sTimeCache) - 1] = '\0';
      lv_label_set_text(sTime, sTimeCache);
    }
    sLastShownTenth = tenths;
  }
  if (modeChanged || sLastBarVal != barVal) {
    lv_bar_set_value(sBar, barVal, LV_ANIM_OFF);
    sLastBarVal = barVal;
  }
  if (modeChanged) sLastMode = mode;
}

}  // namespace sgHoldOverlayV2
// === [SEC-06] PAGE 5: PRO GPS DRAG & ECU HYBRID TELEMETRY ==========
/* Page 5: Pro GPS Drag & ECU Hybrid Telemetry Logger.
   320x240, HRC dark theme, borderless cards with 3px accent strips. */


void sgRequestPage(SgPage page);
void sgSetPage(SgPage page);
void sgUiInvalidate();

static void sgPage5SwipeHandler(lv_event_t *event) {
  if (!event || event->code != LV_EVENT_GESTURE) return;
  const lv_dir_t dir = lv_indev_get_gesture_dir((lv_indev_t *)event->param);
  switch (dir) {
    case LV_DIR_LEFT:  sgRequestPage((SgPage)((sgPage + 1) % SG_PAGE_COUNT)); break;
    case LV_DIR_RIGHT: sgRequestPage((SgPage)((sgPage + SG_PAGE_COUNT - 1U) % SG_PAGE_COUNT)); break;
    default: break;
  }
}

namespace sgPage5V2 {

// ---------------------------------------------------------------- NVS keys
static const char *NVS_NS       = "sgauge_cfg";
static const char *NVS_TOP      = "drag_top_spd";
static const char *NVS_BEST_60  = "drag_best_60";
static const char *NVS_BEST_100 = "drag_best_100";
static const char *NVS_TOP_RPM  = "drag_top_rpm";
static const char *NVS_TOP_AFR  = "drag_top_afr";
static const char *NVS_BEST_201 = "drag_best_201";
static const char *NVS_BEST_TRAP = "drag_best_trap";

// ---------------------------------------------------------------- palette
static lv_color_t p5Bg()      { return sgThemeV3::bg(); }
static lv_color_t p5Surface() { return sgThemeV3::card(); }
static lv_color_t p5Text()    { return sgThemeV3::text(); }
static lv_color_t p5Dim()     { return sgThemeV3::dim(); }
static lv_color_t p5Green()   { return sgThemeV3::green(); }
static lv_color_t p5Amber()   { return sgThemeV3::amber(); }
static lv_color_t p5Yellow()  { return sgThemeV3::amber(); }
static lv_color_t p5Red()     { return sgThemeV3::red(); }
static lv_color_t p5White()   { return sgThemeV3::text(); }

// ---------------------------------------------------------------- widgets
static lv_obj_t *sSpeed = nullptr;
static lv_obj_t *sStatePill = nullptr;
static lv_obj_t *sStateText = nullptr;
static lv_obj_t *sSatLabel = nullptr;
static lv_obj_t *sPeakLabel = nullptr;

static lv_obj_t *sTopSpeed = nullptr;
static lv_obj_t *sDelta = nullptr;
static lv_obj_t *sDeltaTitle = nullptr;
static lv_obj_t *sSnapshot = nullptr;

static lv_obj_t *sTime60 = nullptr;
static lv_obj_t *sBest60 = nullptr;
static lv_obj_t *sTime100 = nullptr;
static lv_obj_t *sBest100 = nullptr;
static lv_obj_t *sTime201 = nullptr;
static lv_obj_t *sBest201 = nullptr;
static lv_obj_t *sTrapSpeed = nullptr;
static lv_obj_t *sBestTrap = nullptr;

static inline void p5MakeBar(lv_obj_t *o) {
  if (!o) return;
  // Slim transparent header: no filled panel, only a 1px hairline at y=22.
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_bg_color(o, p5Bg(), LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 0, LV_PART_MAIN);
  lv_obj_set_style_border_color(o, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(o, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static inline void p5MakeCard(lv_obj_t *o, lv_color_t fill) {
  if (!o) return;
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(o, fill, LV_PART_MAIN);
  lv_obj_set_style_border_width(o, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(o, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(o, 4, LV_PART_MAIN);
  lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *makeRect(lv_obj_t *parent, int x, int y, int w, int h,
                         lv_color_t color, lv_opa_t opa, int radius = 0) {
  lv_obj_t *obj = lv_obj_create(parent);
  lv_obj_set_pos(obj, x, y);
  lv_obj_set_size(obj, w, h);
  lv_obj_set_style_bg_color(obj, color, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(obj, opa, LV_PART_MAIN);
  lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
  lv_obj_set_style_radius(obj, radius, LV_PART_MAIN);
  lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
  lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
  return obj;
}

static lv_obj_t *makeLabel(lv_obj_t *parent, const char *text, int x, int y, int w,
                          lv_color_t color, const lv_font_t *font,
                          lv_text_align_t align = LV_TEXT_ALIGN_LEFT) {
  lv_obj_t *obj = lv_label_create(parent);
  lv_label_set_text(obj, text ? text : "");
  lv_obj_set_pos(obj, x, y);
  lv_obj_set_width(obj, w);
  lv_obj_set_style_text_color(obj, color, LV_PART_MAIN);
  lv_obj_set_style_text_font(obj, font, LV_PART_MAIN);
  lv_obj_set_style_text_align(obj, align, LV_PART_MAIN);
  lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
  lv_obj_set_style_border_opa(obj, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
  lv_label_set_long_mode(obj, LV_LABEL_LONG_CLIP);
  return obj;
}

static void setText(lv_obj_t *obj, const char *text) {
  if (!obj) return;
  const char *old = lv_label_get_text(obj);
  if (!old || strcmp(old, text) != 0) lv_label_set_text(obj, text);
}

static void setTextColor(lv_obj_t *obj, lv_color_t color) {
  if (!obj) return;
  const lv_color_t old = lv_obj_get_style_text_color(obj, LV_PART_MAIN);
  if (old.full != color.full) lv_obj_set_style_text_color(obj, color, LV_PART_MAIN);
}

static void setBgColor(lv_obj_t *obj, lv_color_t color) {
  if (!obj) return;
  const lv_color_t old = lv_obj_get_style_bg_color(obj, LV_PART_MAIN);
  if (old.full != color.full) lv_obj_set_style_bg_color(obj, color, LV_PART_MAIN);
}

static lv_obj_t *makeCard(lv_obj_t *parent, int x, int y, int w, int h,
                         lv_color_t accent) {
  lv_obj_t *card = makeRect(parent, x, y, w, h, p5Surface(), LV_OPA_COVER, 3);
  lv_obj_set_style_border_width(card, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(card, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(card, LV_OPA_COVER, LV_PART_MAIN);
  makeRect(card, 0, 0, w, 2, accent, LV_OPA_COVER, 0);
  return card;
}

// ---------------------------------------------------------------- records
static bool sLoaded = false;
static uint16_t sBuiltBg = 0;
static float sTopRecord = 0.0f;
static float sBest60Record = 0.0f;
static float sBest100Record = 0.0f;
static float sBest201Record = 0.0f;
static float sBestTrapRecord = 0.0f;
static float sPrevBest201 = 0.0f;
static float sPrevBest60 = 0.0f;
static uint32_t sTopRpmRecord = 0;
static float sTopAfrRecord = 0.0f;

static bool sTopDirty = false;
static bool sBest60Dirty = false;
static bool sBest100Dirty = false;
static bool sBest201Dirty = false;
static bool sBestTrapDirty = false;

static uint32_t sLastLoadAttemptMs = 0;
static uint32_t sFlushRetryMs = 0;
static uint32_t sFlushLastAttemptMs = 0;
static bool sFlushForcePending = false;
static const uint32_t SG_P5_FLUSH_DELAY_MS = 2000UL;  // หน่วงการเขียน (ไม่เขียนทีละครั้ง/เฟรม)

static void loadRecords() {
  if (sLoaded) return;
  const uint32_t now = millis();
  if (sLastLoadAttemptMs != 0 && (int32_t)(now - sLastLoadAttemptMs) < 2000) return;
  sLastLoadAttemptMs = now;

  Preferences prefs;
  if (!prefs.begin(NVS_NS, true)) return;

  sTopRecord = prefs.getFloat(NVS_TOP, 0.0f);
  sBest60Record = prefs.getFloat(NVS_BEST_60, 0.0f);
  sBest100Record = prefs.getFloat(NVS_BEST_100, 0.0f);
  sBest201Record = prefs.getFloat(NVS_BEST_201, 0.0f);
  sBestTrapRecord = prefs.getFloat(NVS_BEST_TRAP, 0.0f);
  sTopRpmRecord = prefs.getUInt(NVS_TOP_RPM, 0);
  sTopAfrRecord = prefs.getFloat(NVS_TOP_AFR, 0.0f);
  prefs.end();
  sLoaded = true;
}

static void flushRecords() {
  if (!sTopDirty && !sBest60Dirty && !sBest100Dirty &&
      !sBest201Dirty && !sBestTrapDirty) return;

  const uint32_t now = millis();
  if (sFlushRetryMs != 0 && (int32_t)(now - sFlushRetryMs) < 0) return;

  Preferences prefs;
  if (!prefs.begin(NVS_NS, false)) {
    sFlushRetryMs = now + 2000UL;
    return;
  }

  bool ok = true;
  if (sTopDirty) {
    if (prefs.putFloat(NVS_TOP, sTopRecord) == 0) ok = false;
    if (ok && prefs.putUInt(NVS_TOP_RPM, sTopRpmRecord) == 0) ok = false;
    if (ok && prefs.putFloat(NVS_TOP_AFR, sTopAfrRecord) == 0) ok = false;
  }
  if (ok && sBest60Dirty && prefs.putFloat(NVS_BEST_60, sBest60Record) == 0) ok = false;
  if (ok && sBest100Dirty && prefs.putFloat(NVS_BEST_100, sBest100Record) == 0) ok = false;
  if (ok && sBest201Dirty && prefs.putFloat(NVS_BEST_201, sBest201Record) == 0) ok = false;
  if (ok && sBestTrapDirty && prefs.putFloat(NVS_BEST_TRAP, sBestTrapRecord) == 0) ok = false;
  prefs.end();

  if (ok) {
    sTopDirty = sBest60Dirty = sBest100Dirty = false;
    sBest201Dirty = sBestTrapDirty = false;
    sFlushRetryMs = 0;
  } else {
    sFlushRetryMs = now + 2000UL;
  }
}

static bool p5HasDirty() {
  return sTopDirty || sBest60Dirty || sBest100Dirty || sBest201Dirty || sBestTrapDirty;
}

// เรียกจาก loop() ของ main.cpp (นอก lv_timer_handler()) เท่านั้น ไม่เรียกจาก
// backgroundTick / LVGL timer / callback BLE-GPS เพราะจะเขียน NVS ระหว่างวาดจอ
// dirty flags คือรายการค่าที่รอเขียน (การเปลี่ยนหลายค่าก่อน flush ถูกรวบรวมเป็น
// ธุรกรรมเดียว) ถ้าเขียนไม่สำเร็จ/ตัดกลางทาง flushRecords() ยังไม่ล้าง dirty
// และจะลองอีกครั้งหลังสัญญาณ retry อยู่จึงไม่สูญเสียค่า
inline void flushPending(uint32_t now, bool force) {
  if (!p5HasDirty()) return;
  if (sFlushRetryMs != 0 && (int32_t)(now - sFlushRetryMs) < 0) return;
  if (!force && sFlushLastAttemptMs != 0 &&
      (uint32_t)(now - sFlushLastAttemptMs) < SG_P5_FLUSH_DELAY_MS) return;
  sFlushLastAttemptMs = now;
  flushRecords();
}

// ดึง(แล้วล้าง)คำขอให้เขียนทันที เช่น จบการวิ่ง 201m เพื่อไม่ให้ BEST/เวลารอ
// อยู่ใน RAM นานเกินกว่าจะเขียน Flash
inline bool takeFlushForce() {
  const bool f = sFlushForcePending;
  sFlushForcePending = false;
  return f;
}

static void clearRecords() {
  Preferences prefs;
  if (prefs.begin(NVS_NS, false)) {
    prefs.remove(NVS_TOP);
    prefs.remove(NVS_BEST_60);
    prefs.remove(NVS_BEST_100);
    prefs.remove(NVS_TOP_RPM);
    prefs.remove(NVS_TOP_AFR);
    prefs.remove(NVS_BEST_201);
    prefs.remove(NVS_BEST_TRAP);
    prefs.end();
  }
  sTopRecord = sBest60Record = sBest100Record = 0.0f;
  sBest201Record = sBestTrapRecord = 0.0f;
  sTopRpmRecord = 0;
  sTopAfrRecord = 0.0f;
  sTopDirty = sBest60Dirty = sBest100Dirty = false;
  sBest201Dirty = sBestTrapDirty = false;
}

// ---------------------------------------------------------------- run state
enum DragState : uint8_t { NO_GPS, STOP_TO_ARM, ARMED, RUNNING, DONE };
static DragState sState = NO_GPS;

static float sDistM = 0.0f;
static float sRunTotal = 0.0f;
static float sRolloutTime = 0.0f;
static float sElapsed = 0.0f;
static float sLocked60 = -1.0f;
static float sLocked100 = -1.0f;
static float sLocked201 = -1.0f;
static float sTrapSpeedValue = 0.0f;
static float sPeakG = 0.0f;
static float sPrevSpeed = 0.0f;

// DONE -> ARMED ต้องหยุดนิ่งจริงก่อน (หน่วย km/h) เพื่อไม่ให้การวิ่ต่ำชั่วคราว
// ทำให้รอบที่ยังวิ่งอยู่ถูกทิ้ง
static const float SG_P5_REARM_SPEED_KMH = 2.0f;
static const uint32_t SG_P5_REARM_HOLD_MS = 1000UL;
static uint32_t sDoneStopSinceMs = 0;

static bool sTimingStarted = false;
static bool sRunActive = false;
static bool sKeepLastTimes = false;  // DONE -> ARMED 후에도 마지막 라운드 시간 표시 유지
static bool s60Locked = false;
static bool s100Locked = false;
static bool s201Locked = false;
static bool sTrapDone = false;

static uint32_t sLastTickMs = 0;
static uint32_t sLastPaintMs = 0;

static bool sClearArmed = false;
static uint32_t sClearArmUntilMs = 0;

static bool stopped() { return sgGauge.speedKmh <= 1; }

static void clearRunTimingOnly() {
  sKeepLastTimes = false;
  sDistM = 0.0f;
  sRunTotal = 0.0f;
  sRolloutTime = 0.0f;
  sElapsed = 0.0f;
  sLocked60 = -1.0f;
  sLocked100 = -1.0f;
  sLocked201 = -1.0f;
  sTrapSpeedValue = 0.0f;
  sPeakG = 0.0f;
  sPrevSpeed = 0.0f;
  sTimingStarted = false;
  sRunActive = false;
  s60Locked = false;
  s100Locked = false;
  s201Locked = false;
  sTrapDone = false;
}

static void clearCurrentRun() {
  clearRunTimingOnly();
  sLastTickMs = millis();
  if (sgGauge.gpsSats < 4) sState = NO_GPS;
  else if (sgGauge.speedKmh <= 1) sState = ARMED;
  else sState = STOP_TO_ARM;
}

const char *holdPreview() {
  const uint32_t now = millis();
  const bool clearReady = sClearArmed && stopped() &&
      (int32_t)(sClearArmUntilMs - now) > 0;
  return clearReady ? "HOLD 0.8s: CLEAR DRAG RECORDS"
                    : "HOLD 0.8s: RESET CURRENT RUN";
}

// หน่วยความจำร่วมสำหรับ hold: IO35 (09_SG_Input) และสัมผัส (overlay ในไฟล์นี้)
// ไม่ให้ action เดิมเกิดสองครั้งเมื่อทั้งสองถูกกดค้างซ้อนกัน
static uint32_t sHoldActionLastMs = 0;
static const uint32_t SG_P5_HOLD_ACTION_GUARD_MS = 500UL;

static bool sgPage5HoldClaim(uint32_t now) {
  if (sHoldActionLastMs != 0 &&
      (uint32_t)(now - sHoldActionLastMs) < SG_P5_HOLD_ACTION_GUARD_MS) return false;
  sHoldActionLastMs = now;
  return true;
}

void handleHold() {
  const uint32_t now = millis();
  if (!sgPage5HoldClaim(now)) return;  // ถูกจดไว้จากการ hold อันล่าสุด (IO35/สัมผัส)
  const bool clearReady = sClearArmed && stopped() &&
      (int32_t)(sClearArmUntilMs - now) > 0;

  if (clearReady) {
    clearRecords();
    sClearArmed = false;
    sClearArmUntilMs = 0;
    clearCurrentRun();
    return;
  }

  clearCurrentRun();
  if (stopped()) {
    sClearArmed = true;
    sClearArmUntilMs = now + 5000UL;
  } else {
    sClearArmed = false;
    sClearArmUntilMs = 0;
  }
}

void backgroundTick() {
  loadRecords();

  const uint32_t now = millis();
  const float speed = (float)sgGauge.speedKmh;
  const bool gpsOk = sgGauge.gpsSats >= 4;
  const bool stoppedNow = speed <= 1.0f;

  if (sClearArmed &&
      ((int32_t)(sClearArmUntilMs - now) <= 0 || speed > 1.0f)) {
    sClearArmed = false;
    sClearArmUntilMs = 0;
  }

  if (sLastTickMs == 0) {
    sLastTickMs = now;
    sPrevSpeed = speed;
    return;
  }

  float dt = (float)(now - sLastTickMs) / 1000.0f;
  sLastTickMs = now;
  if (dt < 0.0f || dt > 0.25f) dt = 0.0f;

  // Top speed is an all-GPS-visibility record, not only an armed run.
  if (gpsOk && speed > 2.0f && speed > sTopRecord) {
    sTopRecord = speed;
    sTopRpmRecord = sgGauge.rpm;
    sTopAfrRecord = sgGauge.afr;
    sTopDirty = true;
  }

  if (!gpsOk) {
    if (sRunActive || (sTimingStarted && sState != DONE)) {
      // ไม่เขียน NVS ใน tick: เซียน flag แล้วให้ loop() flush เสร็จ
      // (รอบ DONE คงอยู่แม้ GPS หลุดชั่วคราว เพื่อไม่ให้ทิ้งเวลาที่จบที่แล้ว)
      if (sTimingStarted) sFlushForcePending = true;
      clearRunTimingOnly();
      sState = NO_GPS;
    }
    return;
  }

  if (sState == DONE) {
    // DONE ติดอยู่: เก็บเวลา/ BEST ของ 201m ไว้บนจอแม้ย้อนตัดผ่าน 201m แล้ว
    // เร่งความเร็วต่อ ฟังเฉพาะการหยุดจริง (< 2 km/h ต่อเนื่อง ~1 วิ) จึงคืน
    // สภาวะ ARMED เพื่อให้เริ่มรอบใหม่ได้ ไม่มีการล้าง run ตอนความเร็ว >= 2
    if (speed < SG_P5_REARM_SPEED_KMH) {
      if (sDoneStopSinceMs == 0) {
        sDoneStopSinceMs = now;
      } else if ((uint32_t)(now - sDoneStopSinceMs) >= SG_P5_REARM_HOLD_MS) {
        sDoneStopSinceMs = 0;
        sRunActive = false;
        sKeepLastTimes = true;  // คงเวลา/ BEST ของรอบ DONE ให้แสดงต่อ
        sPrevSpeed = speed;
        sState = ARMED;
      }
    } else {
      sDoneStopSinceMs = 0;  // เร่งความเร็วอีกครั้ง: ยัง DONE อยู่
    }
    return;
  }

  if (sState == NO_GPS || sState == STOP_TO_ARM) {
    if (stoppedNow) {
      if (!sKeepLastTimes) clearRunTimingOnly();
      sState = ARMED;
    } else {
      sState = STOP_TO_ARM;
    }
    return;
  }

  if (sState == ARMED) {
    if (speed >= 2.0f) {
      clearRunTimingOnly();  // เริ่มรอบใหม่: ล้างเวลารอบก่อนและปลด sKeepLastTimes
      sRunActive = true;
      sState = RUNNING;
      sPrevSpeed = speed;
    } else if (speed > 1.0f) {
      sState = STOP_TO_ARM;
    } else if (!sKeepLastTimes) {
      clearRunTimingOnly();
      sState = ARMED;
    }
    // sKeepLastTimes: คงเวลา/ BEST ของรอบ DONE ล่าสุดให้เห็นขณะหยุด/ARMED
    // (การเริ่มรอบใหม่ข้างบน clearRunTimingOnly() จึงล้างทั้งเวลาและแฟล็ก)
    return;
  }

  if (sState == RUNNING) {
    if (dt > 0.0f) {
      if (!sTimingStarted && speed < 2.0f) {
        if (stoppedNow) {
          clearRunTimingOnly();
          sState = ARMED;
        } else {
          clearRunTimingOnly();
          sState = STOP_TO_ARM;
        }
        sPrevSpeed = speed;
        return;
      }

      const float prevSpeed = sPrevSpeed;
      const float prevDist = sDistM;
      const float prevElapsed = sElapsed;
      const float newDist = sDistM + (speed / 3.6f) * dt;
      sRunTotal += dt;

      const float g = fabsf((speed - prevSpeed) / 3.6f) / (dt * 9.81f);
      if (g > sPeakG) sPeakG = g;

      if (!sTimingStarted) {
        sDistM = newDist;
        if (sDistM >= 0.3048f) {
          sTimingStarted = true;
          sRolloutTime = sRunTotal;
          sElapsed = 0.0f;
        }
      } else {
        sDistM = newDist;
        sElapsed = sRunTotal - sRolloutTime;
      }

      if (sTimingStarted) {
        if (!s60Locked && speed >= 60.0f) {
          sPrevBest60 = sBest60Record;
          sLocked60 = sElapsed;
          s60Locked = true;
          if (sBest60Record <= 0.0f || sLocked60 < sBest60Record) {
            sBest60Record = sLocked60;
            sBest60Dirty = true;
          }
        }
        if (!s100Locked && speed >= 100.0f) {
          sLocked100 = sElapsed;
          s100Locked = true;
          if (sBest100Record <= 0.0f || sLocked100 < sBest100Record) {
            sBest100Record = sLocked100;
            sBest100Dirty = true;
          }
        }

        if (!s201Locked && prevDist < 201.0f && newDist >= 201.0f) {
          const float span = newDist - prevDist;
          const float frac = span > 0.0f ? (201.0f - prevDist) / span : 1.0f;
          const float f = frac < 0.0f ? 0.0f : (frac > 1.0f ? 1.0f : frac);
          sTrapSpeedValue = prevSpeed + f * (speed - prevSpeed);
          sLocked201 = prevElapsed + dt * f;
          s201Locked = true;
          sTrapDone = true;
          sDistM = 201.0f;
          sElapsed = sLocked201;
          sState = DONE;
          sRunActive = false;
          sDoneStopSinceMs = 0;
          sFlushForcePending = true;  // loop() จะเขียน BEST/เวลาให้สำเร็จทันที

          sPrevBest201 = sBest201Record;
          if (sBest201Record <= 0.0f || sLocked201 < sBest201Record) {
            sBest201Record = sLocked201;
            sBest201Dirty = true;
          }
          if (sBestTrapRecord <= 0.0f || sTrapSpeedValue > sBestTrapRecord) {
            sBestTrapRecord = sTrapSpeedValue;
            sBestTrapDirty = true;
          }
          // ไม่เรียก flushRecords() ที่นี่: loop() จะเขียนตาม sFlushForcePending
        }
      }
      sPrevSpeed = speed;
    }

    if (stoppedNow) {
      if (!sTimingStarted) {
        clearRunTimingOnly();
        sState = ARMED;
      } else {
        sRunActive = false;
        sState = DONE;
        sDoneStopSinceMs = 0;
        sFlushForcePending = true;  // flush จาก loop() ไม่ใช่จาก tick
      }
    }
  }
}

// ---------------------------------------------------------------- build
static void teardown() {
  sSpeed = sStatePill = sStateText = sSatLabel = sPeakLabel = nullptr;
  sTopSpeed = sDelta = sDeltaTitle = sSnapshot = nullptr;
  sTime60 = sBest60 = sTime100 = sBest100 = nullptr;
  sTime201 = sBest201 = sTrapSpeed = sBestTrap = nullptr;
  sBuiltBg = 0;
}

void build(lv_obj_t *root) {
  teardown();
  lv_obj_set_style_bg_color(root, p5Bg(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  // Opaque root surface only - no bitmap backdrop (assets removed to save flash).
  sgThemeV3::refresh();
  sBuiltBg = sgThemeV3::bg().full;
  sLastPaintMs = 0;
  sLastTickMs = millis();
  sPrevSpeed = (float)sgGauge.speedKmh;  // กัน g-spike ตัวแรกหลัง rebuild
  sClearArmed = false;
  sClearArmUntilMs = 0;
  // ไม่เรียก clearCurrentRun() ที่นี่: การ rebuild หน้า (สลับหน้า/เปิดใหม่/theme
  // เปลี่ยน) ต้องคง run ที่กำลังวิ่งหรือรอบที่จบ DONE ไว้ให้แสดงและใช้ต่อ
  // การล้าง run ทำได้เฉพาะการ hold reset และการเริ่มรอบใหม่ (ARMED -> RUNNING)

  // Left hero: live GPS speed (x=6..180, y=4..92)
  lv_obj_t *left = makeCard(root, 6, 4, 174, 88, p5Red());
  makeLabel(left, "LIVE GPS SPEED", 6, 0, 120, p5Dim(), &lv_font_montserrat_10);
  sSatLabel = makeLabel(left, "[0 SAT]", 116, 0, 54, p5Dim(), &lv_font_montserrat_10,
                        LV_TEXT_ALIGN_RIGHT);
  sSpeed = makeLabel(left, "--", 6, 11, 160, p5Text(), &lv_font_montserrat_16,
                     LV_TEXT_ALIGN_CENTER);
  sStatePill = makeRect(left, 6, 30, 78, 14, p5Red(), LV_OPA_COVER, 6);
  sStateText = makeLabel(sStatePill, "NO GPS", 2, 0, 74, p5Text(),
                         &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);
  makeLabel(left, "km/h", 138, 44, 32, p5Green(), &lv_font_montserrat_10,
            LV_TEXT_ALIGN_RIGHT);
  sPeakLabel = makeLabel(left, "Peak: +0.00G", 6, 44, 128, p5Dim(),
                         &lv_font_montserrat_10, LV_TEXT_ALIGN_RIGHT);

  // Right hero: top speed + delta (201m) + ECU snapshot (x=186..314, y=4..92)
  lv_obj_t *right = makeCard(root, 186, 4, 128, 88, p5Red());
  makeLabel(right, "TOP SPEED (NVS)", 4, 2, 120, p5Dim(), &lv_font_montserrat_10);
  sDeltaTitle = makeLabel(right, "DELTA (201M)", 4, 16, 120, p5Dim(),
                          &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);
  sDelta = makeLabel(right, "--s", 4, 29, 120, p5Dim(), &lv_font_montserrat_12,
                     LV_TEXT_ALIGN_CENTER);
  sTopSpeed = makeLabel(right, "--", 4, 44, 120, p5Text(), &lv_font_montserrat_16,
                        LV_TEXT_ALIGN_CENTER);
  sSnapshot = makeLabel(right, "@-- RPM | AFR --", 4, 64, 120, p5Dim(),
                        &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);

  // Middle: 0-60, 0-100, 201m, trap speed (y=96..208, four 74-wide cards)
  lv_obj_t *card60 = makeCard(root, 6, 96, 74, 112, p5Red());
  makeLabel(card60, "0-60 KM/H", 4, 4, 66, p5Dim(), &lv_font_montserrat_10,
            LV_TEXT_ALIGN_CENTER);
  sTime60 = makeLabel(card60, "--.--s", 4, 34, 66, p5Text(), &lv_font_montserrat_20,
                      LV_TEXT_ALIGN_CENTER);
  sBest60 = makeLabel(card60, "BEST --.--s", 4, 78, 66, p5Dim(), &lv_font_montserrat_10,
                      LV_TEXT_ALIGN_CENTER);

  lv_obj_t *card100 = makeCard(root, 84, 96, 74, 112, p5Red());
  makeLabel(card100, "0-100 KM/H", 4, 4, 66, p5Dim(), &lv_font_montserrat_10,
            LV_TEXT_ALIGN_CENTER);
  sTime100 = makeLabel(card100, "--.--s", 4, 34, 66, p5Text(), &lv_font_montserrat_20,
                       LV_TEXT_ALIGN_CENTER);
  sBest100 = makeLabel(card100, "BEST --.--s", 4, 78, 66, p5Dim(), &lv_font_montserrat_10,
                       LV_TEXT_ALIGN_CENTER);

  lv_obj_t *card201 = makeCard(root, 162, 96, 74, 112, p5Red());
  makeLabel(card201, "201M (1/8)", 4, 4, 66, p5Dim(), &lv_font_montserrat_10,
            LV_TEXT_ALIGN_CENTER);
  sTime201 = makeLabel(card201, "--.--s", 4, 34, 66, p5Text(), &lv_font_montserrat_20,
                       LV_TEXT_ALIGN_CENTER);
  sBest201 = makeLabel(card201, "BEST --.--s", 4, 78, 66, p5Dim(), &lv_font_montserrat_10,
                       LV_TEXT_ALIGN_CENTER);

  lv_obj_t *cardTrap = makeCard(root, 240, 96, 74, 112, p5Red());
  makeLabel(cardTrap, "TRAP SPD", 4, 4, 66, p5Dim(), &lv_font_montserrat_10,
            LV_TEXT_ALIGN_CENTER);
  sTrapSpeed = makeLabel(cardTrap, "--", 4, 34, 66, p5Text(), &lv_font_montserrat_20,
                         LV_TEXT_ALIGN_CENTER);
  sBestTrap = makeLabel(cardTrap, "BEST --", 4, 78, 66, p5Dim(), &lv_font_montserrat_10,
                        LV_TEXT_ALIGN_CENTER);

  // Footer strip (y=222..238)
  lv_obj_t *footer = makeRect(root, 4, 222, 312, 16, p5Surface(), LV_OPA_COVER, 3);
  p5MakeCard(footer, p5Surface());
  lv_obj_set_style_border_width(footer, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(footer, sgThemeV3::border(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(footer, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_t *footerRule = makeRect(root, 4, 222, 312, 1, p5Red(), LV_OPA_20, 0);
  makeLabel(root, "IO35: TAP=NEXT | HOLD=RESET | 2xHOLD=CLR NVS",
            4, 225, 312, p5Dim(), &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);

  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, sgPage5SwipeHandler, LV_EVENT_GESTURE, NULL);
}

// ---------------------------------------------------------------- update
void update(uint32_t now) {
  sgThemeV3::refresh();
  if (sgThemeV3::paletteChanged()) {
    sgUiInvalidate();
    return;
  }
  if (sBuiltBg != sgThemeV3::bg().full) {
    sgUiInvalidate();
    return;
  }
  const bool styleDue = (sLastPaintMs == 0 || (now - sLastPaintMs) >= 100UL);
  const bool gpsOk = sgGauge.gpsSats >= 4;
  const bool stoppedNow = sgGauge.speedKmh <= 1;
  const bool runActive = (sState == RUNNING && sTimingStarted);
  char text[48];

  if (gpsOk) {
    snprintf(text, sizeof(text), "%.0f", (float)sgGauge.speedKmh);
  } else {
    snprintf(text, sizeof(text), "--");
  }
  setText(sSpeed, text);

  snprintf(text, sizeof(text), "[%u SAT]", (unsigned)sgGauge.gpsSats);
  setText(sSatLabel, text);
  snprintf(text, sizeof(text), "Peak: +%.2fG", (double)sPeakG);
  setText(sPeakLabel, text);

  const char *stateText = "STOP TO ARM";
  lv_color_t stateColor = p5Yellow();
  if (!gpsOk) {
    stateText = "NO GPS";
    stateColor = p5Red();
  } else if (sState == RUNNING) {
    stateText = "RUNNING";
    stateColor = p5Red();
  } else if (sState == DONE) {
    stateText = "DONE";
    stateColor = sgThemeV3::cyan();
  } else if (sState == ARMED || stoppedNow) {
    stateText = "ARMED";
    stateColor = p5Green();
  }
  setText(sStateText, stateText);
  if (styleDue) {
    setBgColor(sStatePill, stateColor);
    setTextColor(sStateText,
        sgThemeV3::isDayLocked() ? lv_color_hex(0xFFFFFF)
        : ((sState == DONE || sState == ARMED) ? lv_color_hex(0x000000)
                                              : lv_color_hex(0xF4F4F4)));
  }

  if (sTopRecord > 0.0f) snprintf(text, sizeof(text), "%.0f", sTopRecord);
  else snprintf(text, sizeof(text), "--");
  setText(sTopSpeed, text);

  bool hasDelta = false;
  float delta = 0.0f;
  if (sLocked201 >= 0.0f && sPrevBest201 > 0.0f) {
    delta = sLocked201 - sPrevBest201;
    hasDelta = true;
    setText(sDeltaTitle, "DELTA (201M)");
  } else if (sLocked60 >= 0.0f && sPrevBest60 > 0.0f) {
    delta = sLocked60 - sPrevBest60;
    hasDelta = true;
    setText(sDeltaTitle, "DELTA (0-60)");
  } else {
    setText(sDeltaTitle, "DELTA (201M)");
  }

  if (!hasDelta) {
    snprintf(text, sizeof(text), "--s");
    setTextColor(sDelta, p5Dim());
  } else if (delta < -0.005f) {
    snprintf(text, sizeof(text), "%.2fs", (double)delta);
    setTextColor(sDelta, p5Green());
  } else if (delta >= 0.0f) {
    snprintf(text, sizeof(text), "+%.2fs", (double)delta);
    setTextColor(sDelta, p5Red());
  } else {
    snprintf(text, sizeof(text), "%.2fs", (double)delta);
    setTextColor(sDelta, p5Red());
  }
  setText(sDelta, text);

  if (sTopRecord > 0.0f) {
    snprintf(text, sizeof(text), "@%u RPM | AFR %.1f",
             (unsigned)sTopRpmRecord, (double)sTopAfrRecord);
  } else {
    snprintf(text, sizeof(text), "@-- RPM | AFR --");
  }
  setText(sSnapshot, text);

  const float t60 = sLocked60 >= 0.0f ? sLocked60 : (runActive ? sElapsed : -1.0f);
  const float t100 = sLocked100 >= 0.0f ? sLocked100 : (runActive ? sElapsed : -1.0f);
  const float t201 = s201Locked ? sLocked201 : (runActive ? sElapsed : -1.0f);

  if (t60 >= 0.0f) snprintf(text, sizeof(text), "%.1fs", (double)t60);
  else snprintf(text, sizeof(text), "--.--s");
  setText(sTime60, text);

  if (t100 >= 0.0f) snprintf(text, sizeof(text), "%.1fs", (double)t100);
  else snprintf(text, sizeof(text), "--.--s");
  setText(sTime100, text);

  if (t201 >= 0.0f) snprintf(text, sizeof(text), "%.1fs", (double)t201);
  else snprintf(text, sizeof(text), "--.--s");
  setText(sTime201, text);

  if (sBest60Record > 0.0f) snprintf(text, sizeof(text), "BEST %.2fs", (double)sBest60Record);
  else snprintf(text, sizeof(text), "BEST --.--s");
  setText(sBest60, text);

  if (sBest100Record > 0.0f) snprintf(text, sizeof(text), "BEST %.2fs", (double)sBest100Record);
  else snprintf(text, sizeof(text), "BEST --.--s");
  setText(sBest100, text);

  if (sBest201Record > 0.0f) snprintf(text, sizeof(text), "BEST %.2fs", (double)sBest201Record);
  else snprintf(text, sizeof(text), "BEST --.--s");
  setText(sBest201, text);

  if (s201Locked) snprintf(text, sizeof(text), "%.0f", sTrapSpeedValue);
  else if (runActive) snprintf(text, sizeof(text), "%.0f", (float)sgGauge.speedKmh);
  else snprintf(text, sizeof(text), "--");
  setText(sTrapSpeed, text);

  if (sBestTrapRecord > 0.0f) snprintf(text, sizeof(text), "BEST %u",
                                      (unsigned)lroundf(sBestTrapRecord));
  else snprintf(text, sizeof(text), "BEST --");
  setText(sBestTrap, text);

  if (styleDue) sLastPaintMs = now;
}

void init() { loadRecords(); }

}  // namespace sgPage5V2
