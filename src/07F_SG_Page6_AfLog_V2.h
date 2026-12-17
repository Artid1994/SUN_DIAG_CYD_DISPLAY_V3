#pragma once
/*
 * 07F_SG_Page6_AfLog_V2.h
 * SUN DIAG GAUGE - CYD 2.8" ILI9341 320x240 (ESP32-2432S028)
 * Page 6: AF LOG Matrix (V2/V3 dark-carbon UI, LVGL 8.3/8.4 compatible)
 *
 * STANDALONE HEADER - included by 07_SG_UI.h and driven from main.cpp loop().
 * It builds its own full-screen 320x240 container (build/teardown) and owns the
 * AF LOG matrix in RAM. Teardown()/build() preserve that data; only init() (boot)
 * or the user CLEAR button empties it.
 *
 * DATA MODEL
 *   12 RPM rows x 8 TPS columns = 96 cells, stored in RAM for 3 modes:
 *     0 = AFR, 1 = IGN (ignition degrees), 2 = INJ (injector ms)
 *   MODE_TUNE (3) is a view only: it computes +/-% from the AFR column and
 *   never adds a fourth matrix slot.
 *   Each cell stores a running average (sum / count) and its sample count.
 *   No label zoom/scaling transform is used anywhere (known LVGL pitfall: 0px label text).
 *
 * PERSISTENCE ACROSS PAGE SWITCHES
 *   The matrix (sCell), ptsCount, isRecording, isFollowing, mode and viewport live
 *   in file-scope statics and are never cleared by teardown() or build().
 *   teardown() deletes only the LVGL container; build() re-creates it and repaints
 *   the existing values (96 labels once). init() is the explicit boot reset
 *   (called once from setup()); build() additionally clears only when the very
 *   first build happens with zero samples collected, so data that backgroundTick()
 *   accumulated while Page 6 was closed is kept.
 *
 * BACKGROUND CAPTURE (single accumulation site)
 *   backgroundTick() runs every loop() pass even when Page 6 is not active and
 *   while isBuilt == false. It samples at most 10 Hz (100 ms limiter) and only
 *   when sgBleIsConnected() && isRecording() && sgGauge.rpm >= 1000.
 *   update() paints LVGL widgets only when isBuilt is true and contains NO
 *   sampling code, so accumulation happens in exactly one place.
 *
 * RPM BUCKETS (12 rows, exact 1000 RPM starts; row 11 also holds >=12000)
 *   row 0:   1000
 *   row 1:   2000
 *   row 2:   3000
 *   row 3:   4000
 *   row 4:   5000
 *   row 5:   6000
 *   row 6:   7000
 *   row 7:   8000
 *   row 8:   9000
 *   row 9:   10000
 *   row 10:  11000
 *   row 11:  12000+ (rpm >= 12000 clamped to row 11)
 *   kRpmBins[] holds the bin starts and rpmRow() maps live rpm to the row
 *   whose start is the next threshold > rpm. The same function drives logging
 *   and FOLLOW/highlighting, so the active cell always matches the logged cell.
 *
 * TPS COLUMNS (8)
 *   0, 5, 10, 20, 35, 50, 75, 100 %
 *   tpsCol() uses the midpoint between neighbours:
 *     <2.5 -> 0, <7.5 -> 5, <15 -> 10, <27.5 -> 20,
 *     <42.5 -> 35, <62.5 -> 50, <87.5 -> 75, else 100
 *
 * CELL INDEX
 *   idx = rpmRow * 8 + tpsCol   (0..95, row-major)
 *   row 0 = lowest RPM at the top of the grid; row 11 = highest at the bottom.
 *
 * SAMPLE CONDITION (backgroundTick(), max 10 samples/s / one per 100 ms)
 *   sgBleIsConnected()  ==  sgBle::connected && sgBle::subscribed
 *   NOTE: sgBle::connected is a file-static inside 02_SG_BleClient.h and is not
 *   visible from another translation unit, so the project public accessor
 *   sgBleIsConnected() is used instead (same condition).
 *   AND isRecording() == true (REC/STOP toggles it; default ON)
 *   AND sgGauge.rpm >= 1000
 *   The limiter advances every 100 ms even when the gate is closed, so a sample
 *   is never taken twice for the same tick and the rate cannot exceed 10 Hz.
 *
 * LAYOUT (320x240)
 *   frameless    y    0..239  (no top bar)
 *   control strip y   4.. 26  tabs [AFR][IGN][INJ][TUN] left,
 *                           [REC/STOP][FOLLOW][CLEAR] right
 *   matrix grid  y  29..220 TPS header 29..40, 12 rows x 15 px 40..220,
 *                            left RPM column 0..43, 8 data columns x=44..316 (34 px)
 *   footer bar   y 220..238   REC indicator, CELL xx/96, live RPM/TPS, PTS count
 *
 * LIFE CYCLE / ACTIONS
 *   init()         explicit boot reset (empty matrix, AFR, REC ON, FOLLOW ON).
 *                  Called once from setup(); never called by teardown/build().
 *   build(root)    create a 320x240 container in root, build all widgets and
 *                  repaint the CURRENT matrix. Does not clear captured data.
 *   update()       paint-only when isBuilt; never samples, never builds.
 *   teardown()     delete the page container; matrix/pts/mode/recording/follow
 *                  are preserved so a rebuild shows the last log.
 *   backgroundTick() 10 Hz capture from loop(), runs with no page and no widgets.
 *   onTap()        toggle REC/STOP (same action as the REC/STOP button); mode unchanged
 *   onHold08s()    cycle mode AFR -> IGN -> INJ -> TUNE -> AFR (same as tabs)
 *
 * PERFORMANCE: only the active cell label is refreshed every frame (1 label).
 * 96 labels on scroll/mode change / rebuild / CLEAR. Dirty flags
 * prevent per-frame full-grid refreshes. No label zoom/scaling transform.
 * Accumulation happens only in backgroundTick(); update() only paints.
 */

// Include order matters: 09_SG_Input.h includes 07_SG_UI_V2_ALL.h, and 07 includes
// 09 back. Processing 09 first lets the theme (sgThemeV3) be fully defined before
// 09's own code is compiled, matching the order used by main.cpp.
#include "09_SG_Input.h"        // pulls 07_SG_UI_V2_ALL.h (sgThemeV3) + project helpers
#include "07_SG_UI_V2_ALL.h"    // palette, rect/label/setText helpers
#include "02_SG_BleClient.h"    // sgBleIsConnected()
#include "01_SG_Model.h"        // sgGauge: rpm (live display)/rpmFiltered/tps/afr/ignitionDeg/injectorMs
#include "00_SG_Config.h"       // project config / sgThemeMode

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

namespace sgPage6V2 {

// ============================== CONSTANTS ==============================
constexpr uint8_t AF_ROWS = 12;                 // RPM buckets
constexpr uint8_t AF_COLS = 8;                  // TPS buckets
constexpr uint8_t AF_CELLS = AF_ROWS * AF_COLS; // 96
constexpr uint32_t AF_SAMPLE_PERIOD_MS = 100UL; // 10 Hz capture limiter

enum Mode : uint8_t {
  MODE_AFR = 0,
  MODE_IGN = 1,
  MODE_INJ = 2,
  MODE_TUNE = 3, // view-only: computes from AFR column, no matrix slot
  MODE_COUNT = 4
};

// ============================== DATA ==============================
struct AfCell {
  float sum;      // running sum of samples
  uint16_t count; // number of samples
  inline float average() const { return (count > 0U) ? (sum / (float)count) : 0.0f; }
};

// The matrix keeps exactly 3 storage slots: AFR/IGN/INJ. MODE_TUNE is a
// view over slot 0 and adds no RAM.
static AfCell sCell[AF_CELLS][3];
static uint16_t sActiveCount[MODE_COUNT]; // cells with count > 0, per mode
static uint32_t sPtsCount;                // total recorded samples, all modes

// ============================== UI STATE ==============================
static lv_obj_t *sPage = nullptr;
static lv_obj_t *sCellLabel[AF_CELLS];
static lv_obj_t *sRowLabel[AF_ROWS];
static lv_obj_t *sHighlight = nullptr; // single border overlay for active cell

static lv_obj_t *sTabBtn[4];
static lv_obj_t *sTabLbl[4];
static lv_obj_t *sRecBtn = nullptr;
static lv_obj_t *sRecLbl = nullptr;
static lv_obj_t *sFollowBtn = nullptr;
static lv_obj_t *sFollowLbl = nullptr;
static lv_obj_t *sClearBtn = nullptr;
static lv_obj_t *sClearLbl = nullptr;

static lv_obj_t *sRecDot = nullptr;
static lv_obj_t *sRecTxt = nullptr;
static lv_obj_t *sCellTxt = nullptr;
static lv_obj_t *sRpmTpsTxt = nullptr;
static lv_obj_t *sPtsTxt = nullptr;

static uint8_t sMode = MODE_AFR;
static bool sRecording = true;
static bool sFollow = true;
static uint8_t sViewTop = 0;       // retained for compatibility; always 0 now
static uint16_t sActiveIdx = 0xFFFF; // 0xFFFF = no live cell
static uint32_t sLastSampleMs = 0;
static uint32_t sLastFooterMs = 0;

static bool sBuilt = false;
static bool sPrimed = false;   // false until the first build of this boot (boot reset)
static bool sDirtyMode = true;
static bool sDirtyScroll = true;
static bool sDirtyActive = true;
static bool sDirtyFooter = true;

// ============================== HELPERS ==============================
inline lv_color_t modeColor(uint8_t m) {
  switch (m) {
    case MODE_IGN: return sgThemeV3::amber();
    case MODE_INJ: return sgThemeV3::green();
    case MODE_TUNE: return sgThemeV3::cyan();
    default:       return sgThemeV3::cyan();
  }
}

// Real-world RPM row starts (12 rows). Both logging and FOLLOW/highlighting
// use this same mapping so the active cell always matches the logged cell.
static const uint16_t kRpmBins[12] = { 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 11000, 12000 };

// Target AFR per TPS column for the MODE_TUNE view.
// Columns: 0, 5, 10, 20, 35, 50, 75, 100 %.
static const float kTargetAfr[AF_COLS] = { 14.0f, 14.0f, 14.0f, 13.5f, 13.5f, 13.5f, 12.8f, 12.8f };

inline uint8_t rpmRow(uint16_t rpm) {
  if (rpm <= kRpmBins[0]) return 0U; // 1000 and below (callers gate >= 1000)
  if (rpm >= kRpmBins[AF_ROWS - 1U]) return AF_ROWS - 1U; // 12000+ -> row 11
  for (uint8_t r = 1U; r < AF_ROWS; ++r) {
    if (rpm < kRpmBins[r]) return (uint8_t)(r - 1U);
  }
  return AF_ROWS - 1U;
}

inline uint8_t tpsCol(float tps) {
  if (tps < 0.0f) tps = 0.0f;
  if (tps > 100.0f) tps = 100.0f;
  if (tps < 2.5f) return 0;
  if (tps < 7.5f) return 1;
  if (tps < 15.0f) return 2;
  if (tps < 27.5f) return 3;
  if (tps < 42.5f) return 4;
  if (tps < 62.5f) return 5;
  if (tps < 87.5f) return 6;
  return 7;
}

inline float modeValue(uint8_t m) {
  switch (m) {
    case MODE_IGN: return sgGauge.ignitionDeg;
    case MODE_INJ: return sgGauge.injectorMs;
    default:       return sgGauge.afr;
  }
}

inline void formatValue(uint8_t m, float v, char *out, size_t n) {
  if (m == MODE_IGN) snprintf(out, n, "%.0f", v);
  else               snprintf(out, n, "%.2f", v);
}

inline void setCellText(uint16_t idx) {
  if (idx >= AF_CELLS) return;
  char buf[16];
  lv_color_t col = sgThemeV3::dim();

  if (sMode == MODE_TUNE) {
    // View-only mode: read the AFR matrix column, never MODE_TUNE data.
    const uint8_t colIdx = (uint8_t)(idx % AF_COLS);
    const AfCell &a = sCell[idx][MODE_AFR];
    if (a.count == 0U) {
      snprintf(buf, sizeof(buf), "--");
    } else {
      const float avgAfr = a.average();
      if (avgAfr <= 5.0f) {
        snprintf(buf, sizeof(buf), "--");
      } else {
        float pct = ((avgAfr / kTargetAfr[colIdx]) - 1.0f) * 100.0f;
        if (fabsf(pct) < 2.0f) {
          snprintf(buf, sizeof(buf), "OK");
          col = sgThemeV3::green();
        } else if (pct > 0.0f) {
          if (pct > 99.0f) pct = 99.0f;
          snprintf(buf, sizeof(buf), "+%.0f%%", pct);
          col = (pct > 5.0f) ? sgThemeV3::red() : sgThemeV3::amber();
        } else {
          if (pct < -99.0f) pct = -99.0f;
          snprintf(buf, sizeof(buf), "%.0f%%", pct);
          col = sgThemeV3::cyan();
        }
      }
    }
  } else {
    const AfCell &ce = sCell[idx][sMode];
    if (ce.count == 0U) snprintf(buf, sizeof(buf), "--");
    else {
      formatValue(sMode, ce.average(), buf, sizeof(buf));
      col = sgThemeV3::text();
    }
  }

  sgThemeV3::setText(sCellLabel[idx], buf);
  sgThemeV3::setTextColor(sCellLabel[idx], col);
}

inline void clearMatrix() {
  memset(sCell, 0, sizeof(sCell));
  memset(sActiveCount, 0, sizeof(sActiveCount));
  sPtsCount = 0;
}

// Explicit boot/reset: called once from setup() before loop(). Clears the matrix
// and restores AFR / REC ON / FOLLOW ON so a power cycle never inherits stale RAM
// data. teardown() and build() never call this.
inline void init() {
  clearMatrix();
  sMode = MODE_AFR;
  sRecording = true;
  sFollow = true;
  sViewTop = 0;
  sActiveIdx = 0xFFFF;
  sLastSampleMs = 0;
  sPrimed = true;
}

// Forward declarations (handlers are defined after the widget builders)
static void onTabEvent(lv_event_t *e);
static void onRecEvent(lv_event_t *);
static void onFollowEvent(lv_event_t *);
static void onClearEvent(lv_event_t *);
inline void teardown();

inline void refreshControls();

inline void updateHighlight() {
  if (sHighlight == nullptr) return;
  if (sActiveIdx == 0xFFFF) {
    lv_obj_add_flag(sHighlight, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  const uint8_t row = (uint8_t)(sActiveIdx / AF_COLS);
  lv_obj_clear_flag(sHighlight, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_pos(sHighlight, 44 + (int)(sActiveIdx % AF_COLS) * 34, 40 + (int)row * 15);
  lv_obj_set_size(sHighlight, 34, 15);
  lv_obj_set_style_bg_opa(sHighlight, LV_OPA_20, LV_PART_MAIN);
  lv_obj_set_style_border_width(sHighlight, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(sHighlight, modeColor(sMode), LV_PART_MAIN);
}

inline void updateRowVisibility();

// With all 12 rows allocated at 15 px inside y=40..220, every cell and every
// row label is always visible; there is no scroll window or hidden row.
inline void refreshAll() {
  for (uint16_t i = 0; i < AF_CELLS; ++i) setCellText(i);
  updateRowVisibility();
  refreshControls();
  updateHighlight();
}

inline void refreshVisible() { refreshAll(); }

inline void refreshActive() {
  if (sActiveIdx != 0xFFFF) setCellText(sActiveIdx);
}

// All 96 cells and all 12 row labels are always visible (no scroll window).
inline void updateRowVisibility() {
  for (uint16_t i = 0; i < AF_CELLS; ++i)
    lv_obj_clear_flag(sCellLabel[i], LV_OBJ_FLAG_HIDDEN);
  for (uint8_t r = 0; r < AF_ROWS; ++r)
    lv_obj_clear_flag(sRowLabel[r], LV_OBJ_FLAG_HIDDEN);
}

// ============================== CONTROLS ==============================
inline lv_obj_t *makeButton(lv_obj_t *parent, int x, int y, int w, int h,
                           const char *txt, lv_color_t color, lv_event_cb_t cb) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_pos(btn, x, y);
  lv_obj_set_size(btn, w, h);
  lv_obj_set_style_bg_color(btn, sgThemeV3::cardSub(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(btn, color, LV_PART_MAIN);
  lv_obj_set_style_radius(btn, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(btn, 0, LV_PART_MAIN);

  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, txt);
  lv_obj_set_style_text_color(lbl, color, LV_PART_MAIN);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, LV_PART_MAIN);
  lv_obj_center(lbl);

  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
  return btn;
}

inline void styleTab(lv_obj_t *btn, lv_obj_t *lbl, bool active, lv_color_t color) {
  if (active) {
    lv_obj_set_style_bg_color(btn, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(btn, color, LV_PART_MAIN);
    sgThemeV3::setTextColor(lbl, lv_color_hex(0x070506)); // dark text on bright tab
  } else {
    lv_obj_set_style_bg_color(btn, sgThemeV3::cardSub(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(btn, sgThemeV3::border(), LV_PART_MAIN);
    sgThemeV3::setTextColor(lbl, sgThemeV3::dim());
  }
}

inline void styleAction(lv_obj_t *btn, lv_obj_t *lbl, bool on, lv_color_t onColor) {
  if (on) {
    lv_obj_set_style_bg_color(btn, onColor, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(btn, onColor, LV_PART_MAIN);
    sgThemeV3::setTextColor(lbl, lv_color_hex(0x070506));
  } else {
    lv_obj_set_style_bg_color(btn, sgThemeV3::cardSub(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(btn, sgThemeV3::border(), LV_PART_MAIN);
    sgThemeV3::setTextColor(lbl, sgThemeV3::dim());
  }
}

inline void refreshControls() {
  for (uint8_t i = 0; i < MODE_COUNT; ++i) styleTab(sTabBtn[i], sTabLbl[i], i == sMode, modeColor(i));

  // REC / STOP: red when recording, dim when stopped
  if (sRecording) {
    lv_obj_set_style_bg_color(sRecBtn, sgThemeV3::red(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sRecBtn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(sRecBtn, sgThemeV3::red(), LV_PART_MAIN);
    sgThemeV3::setTextColor(sRecLbl, lv_color_hex(0x070506));
    sgThemeV3::setText(sRecLbl, "STOP");
  } else {
    lv_obj_set_style_bg_color(sRecBtn, sgThemeV3::cardSub(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sRecBtn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(sRecBtn, sgThemeV3::border(), LV_PART_MAIN);
    sgThemeV3::setTextColor(sRecLbl, sgThemeV3::dim());
    sgThemeV3::setText(sRecLbl, "REC");
  }

  // FOLLOW: green when auto-scroll is on
  styleAction(sFollowBtn, sFollowLbl, sFollow, sgThemeV3::green());

  // CLEAR: secondary amber, never a primary "on" state
  lv_obj_set_style_bg_color(sClearBtn, sgThemeV3::cardSub(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sClearBtn, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_color(sClearBtn, sgThemeV3::amber(), LV_PART_MAIN);
  sgThemeV3::setTextColor(sClearLbl, sgThemeV3::amber());
}

// ============================== BUILD PIECES ==============================
static void buildControls(lv_obj_t *p) {
  sgThemeV3::rect(p, 0, 4, 320, 23, sgThemeV3::card(), LV_OPA_COVER, 0);

  sTabBtn[0] = makeButton(p, 4, 7, 34, 16, "AFR", sgThemeV3::cyan(), onTabEvent);
  sTabBtn[1] = makeButton(p, 40, 7, 34, 16, "IGN", sgThemeV3::amber(), onTabEvent);
  sTabBtn[2] = makeButton(p, 76, 7, 34, 16, "INJ", sgThemeV3::green(), onTabEvent);
  sTabBtn[3] = makeButton(p, 112, 7, 34, 16, "TUN", sgThemeV3::cyan(), onTabEvent);
  sRecBtn = makeButton(p, 150, 7, 46, 16, "REC", sgThemeV3::red(), onRecEvent);
  sFollowBtn = makeButton(p, 200, 7, 58, 16, "FOLLOW", sgThemeV3::green(), onFollowEvent);
  sClearBtn = makeButton(p, 262, 7, 54, 16, "CLEAR", sgThemeV3::amber(), onClearEvent);

  sTabLbl[0] = lv_obj_get_child(sTabBtn[0], 0);
  sTabLbl[1] = lv_obj_get_child(sTabBtn[1], 0);
  sTabLbl[2] = lv_obj_get_child(sTabBtn[2], 0);
  sTabLbl[3] = lv_obj_get_child(sTabBtn[3], 0);
  sRecLbl = lv_obj_get_child(sRecBtn, 0);
  sFollowLbl = lv_obj_get_child(sFollowBtn, 0);
  sClearLbl = lv_obj_get_child(sClearBtn, 0);

  lv_obj_set_user_data(sTabBtn[0], (void *)(intptr_t)MODE_AFR);
  lv_obj_set_user_data(sTabBtn[1], (void *)(intptr_t)MODE_IGN);
  lv_obj_set_user_data(sTabBtn[2], (void *)(intptr_t)MODE_INJ);
  lv_obj_set_user_data(sTabBtn[3], (void *)(intptr_t)MODE_TUNE);
}

static void buildGrid(lv_obj_t *p) {
  // Panel + TPS header + row/column guides. 12 rows x 15 px = 180 px,
  // from y=40 to y=220; the footer starts at y=220.
  sgThemeV3::rect(p, 0, 29, 320, 191, sgThemeV3::card(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 0, 29, 320, 11, sgThemeV3::cardSub(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 0, 40, 320, 1, sgThemeV3::border(), LV_OPA_60, 0);
  sgThemeV3::rect(p, 0, 40, 44, 180, sgThemeV3::cardSub(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 44, 40, 1, 180, sgThemeV3::border(), LV_OPA_60, 0);
  for (int i = 0; i <= 12; ++i)
    sgThemeV3::rect(p, 0, 40 + i * 15, 320, 1, sgThemeV3::border(), LV_OPA_40, 0);

  sgThemeV3::label(p, "RPM", 0, 30, 44, sgThemeV3::dim(), &lv_font_montserrat_10,
                   LV_TEXT_ALIGN_CENTER);
  static const char *tpsLabels[AF_COLS] = {"0", "5", "10", "20", "35", "50", "75", "100"};
  for (uint8_t c = 0; c < AF_COLS; ++c)
    sgThemeV3::label(p, tpsLabels[c], 44 + c * 34, 30, 34, sgThemeV3::text(),
                     &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);

  // Row-start RPM labels for all 12 exact 1000 RPM buckets; all rows stay visible.
  static const char *rpmLabels[AF_ROWS] = {
    "1000", "2000", "3000", "4000", "5000", "6000",
    "7000", "8000", "9000", "10K", "11K", "12K"
  };
  for (uint8_t r = 0; r < AF_ROWS; ++r)
    sRowLabel[r] = sgThemeV3::label(p, rpmLabels[r], 0, 40 + r * 15 + 3, 43,
                                   sgThemeV3::dim(), &lv_font_montserrat_10,
                                   LV_TEXT_ALIGN_CENTER);

  // 96 cell labels (one per matrix cell, current mode only)
  for (uint8_t r = 0; r < AF_ROWS; ++r)
    for (uint8_t c = 0; c < AF_COLS; ++c) {
      const uint16_t idx = (uint16_t)r * AF_COLS + c;
      sCellLabel[idx] = sgThemeV3::label(p, "", 44 + c * 34, 40 + r * 15 + 3, 34,
                                        sgThemeV3::text(), &lv_font_montserrat_10,
                                        LV_TEXT_ALIGN_CENTER);
    }

  // Active-cell border: one overlay object moved/resize, not 96 border styles.
  sHighlight = sgThemeV3::rect(p, 0, 40, 34, 15, lv_color_hex(0x000000), LV_OPA_20, 0);
  lv_obj_set_style_border_width(sHighlight, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(sHighlight, sgThemeV3::cyan(), LV_PART_MAIN);
  lv_obj_add_flag(sHighlight, LV_OBJ_FLAG_HIDDEN);
}

static void buildFooter(lv_obj_t *p) {
  sgThemeV3::rect(p, 0, 220, 320, 18, sgThemeV3::card(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 0, 220, 320, 1, sgThemeV3::accent(), LV_OPA_40, 0);

  sRecDot = sgThemeV3::rect(p, 4, 223, 6, 6, sgThemeV3::green(), LV_OPA_COVER, 10000);
  sRecTxt = sgThemeV3::label(p, "REC", 12, 223, 34, sgThemeV3::green(),
                            &lv_font_montserrat_10);
  sCellTxt = sgThemeV3::label(p, "--/96", 50, 223, 60, sgThemeV3::text(),
                             &lv_font_montserrat_10);
  sRpmTpsTxt = sgThemeV3::label(p, "-- --", 116, 223, 120, sgThemeV3::text(),
                               &lv_font_montserrat_10);
  sPtsTxt = sgThemeV3::label(p, "PTS 0", 240, 223, 76, sgThemeV3::dim(),
                            &lv_font_montserrat_10, LV_TEXT_ALIGN_RIGHT);
}

// ============================== ACTIONS ==============================
static void selectMode(uint8_t m) {
  if (m >= MODE_COUNT || m == sMode) return;
  sMode = m;
  sDirtyMode = true;
  sDirtyActive = true;
  sDirtyFooter = true;
  refreshControls();
}

static void toggleRecording() {
  sRecording = !sRecording;
  if (sRecording) sLastSampleMs = millis() - 100UL; // sample on the next update
  sDirtyFooter = true;
  refreshControls();
}

static void toggleFollow() {
  sFollow = !sFollow;
  if (sFollow) sDirtyScroll = true;
  sDirtyActive = true;
  refreshControls();
}

static void clearAllData() {
  clearMatrix();
  sLastSampleMs = 0; // capture again on the next 100 ms tick
  sDirtyMode = true;
  sDirtyActive = true;
  sDirtyFooter = true;
}

static void onTabEvent(lv_event_t *e) {
  lv_obj_t *btn = lv_event_get_target(e);
  const uint8_t m = (uint8_t)(uintptr_t)lv_obj_get_user_data(btn);
  selectMode(m);
}

static void onRecEvent(lv_event_t *) { if (sBuilt) toggleRecording(); }
static void onFollowEvent(lv_event_t *) { if (sBuilt) toggleFollow(); }
static void onClearEvent(lv_event_t *) { if (sBuilt) clearAllData(); }

// ============================== FOOTER ==============================
inline void updateFooter(bool live, uint16_t rpm) {
  lv_obj_set_style_bg_color(sRecDot, sRecording ? sgThemeV3::green() : sgThemeV3::red(),
                           LV_PART_MAIN);
  sgThemeV3::setText(sRecTxt, sRecording ? "REC" : "STOP");
  sgThemeV3::setTextColor(sRecTxt, sRecording ? sgThemeV3::green() : sgThemeV3::dim());

  char buf[24];
  if (sActiveIdx == 0xFFFF) snprintf(buf, sizeof(buf), "--/96");
  else snprintf(buf, sizeof(buf), "%02u/96", (unsigned)(sActiveIdx + 1U));
  sgThemeV3::setText(sCellTxt, buf);

  if (sMode == MODE_TUNE) {
    // Show the target AFR for the live TPS column (or active cell column).
    uint8_t col = tpsCol(sgPage1V2::calibratedTpsPct());
    if (sActiveIdx != 0xFFFF) col = (uint8_t)(sActiveIdx % AF_COLS);
    snprintf(buf, sizeof(buf), "TUNE TGT %.1f", kTargetAfr[col]);
  } else if (live && rpm >= 1000U)
    snprintf(buf, sizeof(buf), "%u %.0f%%", (unsigned)rpm,
             sgPage1V2::calibratedTpsPct());
  else
    snprintf(buf, sizeof(buf), "-- --");
  sgThemeV3::setText(sRpmTpsTxt, buf);

  snprintf(buf, sizeof(buf), "PTS %lu", (unsigned long)sPtsCount);
  sgThemeV3::setText(sPtsTxt, buf);
}

// ============================== LIVE SYNC ==============================
inline void syncLive() {
  const bool live = sgBleIsConnected();
  const uint16_t rpm = (uint16_t)sgGauge.rpm;
  const bool canShow = live && (rpm >= 1000U);

  const uint8_t r = canShow ? rpmRow(rpm) : 0xFF;
  const uint8_t c = canShow ? tpsCol(sgPage1V2::calibratedTpsPct()) : 0xFF;
  const uint16_t idx = (r != 0xFF && c != 0xFF) ? (uint16_t)r * AF_COLS + c : 0xFFFF;

  if (idx != sActiveIdx) {
    sActiveIdx = idx;
    sDirtyActive = true;
    sDirtyFooter = true;
  }

  if (sFollow && r != 0xFF && sViewTop != 0U) {
    // All 12 rows fit in the grid now, so FOLLOW simply pins the top to 0.
    sViewTop = 0U;
    sDirtyScroll = true;
    sDirtyActive = true;
  }
}

// ============================== PUBLIC API ==============================
// Build the page inside root (typically a full-screen page/screen object).
// A 320x240 transparent container is created; all coordinates are absolute
// inside it. Calling build() twice is a no-op until teardown().
// build() REPAINTS the existing matrix and never clears it: the log survives
// teardown()/build() page switches. Only init() (boot) or the CLEAR button
// empties the cells.
inline void build(lv_obj_t *root) {
  if (sBuilt) return;
  if (!root) root = lv_scr_act();

  teardown(); // remove a previous container if present (matrix data is kept)

  sgThemeV3::refresh();

  sPage = lv_obj_create(root);
  lv_obj_set_pos(sPage, 0, 0);
  lv_obj_set_size(sPage, 320, 240);
  lv_obj_set_style_bg_opa(sPage, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(sPage, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(sPage, 0, LV_PART_MAIN);
  lv_obj_clear_flag(sPage, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

  // Swipe ข้ามหน้า (เดียวกับหน้า 1-5) รวมถึง wrap ครบรอบ 6 หน้า
  lv_obj_add_event_cb(sPage, sgSwipeHandler, LV_EVENT_GESTURE, nullptr);

  buildControls(sPage);
  buildGrid(sPage);
  buildFooter(sPage);

  // First build of this boot: empty matrix + AFR / REC ON / FOLLOW ON.
  // If backgroundTick() already collected samples while Page 6 was closed they
  // are valid boot data and must be shown, so the clear is skipped then.
  if (!sPrimed) {
    if (sPtsCount == 0U) {
      clearMatrix();
      sMode = MODE_AFR;
      sRecording = true;
      sFollow = true;
      sViewTop = 0;
    }
    sPrimed = true;
  }
  sViewTop = 0;
  sActiveIdx = 0xFFFF; // re-acquire the live cell in syncLive() below
  sLastFooterMs = millis();
  sDirtyMode = true;
  sDirtyScroll = true;
  sDirtyActive = true;
  sDirtyFooter = true;

  syncLive();
  refreshAll(); // repaint all 96 cells from the retained RAM matrix
  updateFooter(sgBleIsConnected(), (uint16_t)sgGauge.rpm);
  sBuilt = true;
}

// 10 Hz capture hook, safe to call from loop() on every pass.
// Runs even when Page 6 is not active and while isBuilt == false (no LVGL
// access at all). Accumulates at most once per AF_SAMPLE_PERIOD_MS and only
// when BLE is connected AND recording AND rpm >= 1000. update() contains
// no sampling code, so this is the ONLY accumulation point (no double count).
inline void backgroundTick() {
  // Keep the live cell / scroll viewport in sync even when the page is closed
  // (state only, no LVGL access and no sampling).
  syncLive();

  const uint32_t now = millis();
  if ((uint32_t)(now - sLastSampleMs) < AF_SAMPLE_PERIOD_MS) return;
  sLastSampleMs = now; // advance the limiter even when the gate is closed

  if (!sRecording) return;
  if (!sgBleIsConnected()) return;

  const uint16_t rpm = (uint16_t)sgGauge.rpm;
  if (rpm < 1000U) return;

  const uint8_t r = rpmRow(rpm);
  const uint8_t c = tpsCol(sgPage1V2::calibratedTpsPct());
  const uint16_t idx = (uint16_t)r * AF_COLS + c;
  // MODE_TUNE is view-only: accumulate into AFR so suggestions keep updating.
  const uint8_t logMode = (sMode == MODE_TUNE) ? MODE_AFR : sMode;
  AfCell &ce = sCell[idx][logMode];
  if (ce.count == 0U) sActiveCount[logMode]++;
  ce.sum += modeValue(logMode);
  if (ce.count < 0xFFFFU) ce.count++;
  sPtsCount++;

  // Wake the active page so its next update() paints the new average.
  sDirtyActive = true;
  sDirtyFooter = true;
}

// Paint-only hook for the active Page 6. Never samples telemetry and never
// builds widgets: when the page is not built there is nothing to draw and
// backgroundTick() keeps collecting in RAM. Accumulation lives exclusively in
// backgroundTick() (called from main.cpp loop()), so the two paths cannot
// double-count.
inline void update() {
  if (!sBuilt) return; // no widgets -> no LVGL work, no auto-build here

  syncLive(); // viewport/highlight state only (no sampling, no LVGL paint)

  const uint32_t now = millis();
  const bool live = sgBleIsConnected();
  const uint16_t rpm = (uint16_t)sgGauge.rpm;

  if (sDirtyMode) {
    refreshAll();       // 96 labels (mode changed / first paint)
    sDirtyMode = false;
    sDirtyScroll = false;
    sDirtyActive = false;
  } else {
    if (sDirtyScroll) {
      refreshVisible(); // 96 labels (all rows are visible)
      sDirtyScroll = false;
    }
    if (sDirtyActive) {
      updateHighlight();
      refreshActive();  // 1 label (active cell)
      sDirtyActive = false;
    }
  }

  if (sDirtyFooter || ((uint32_t)(now - sLastFooterMs) >= 100UL)) {
    updateFooter(live, rpm);
    sLastFooterMs = now;
    sDirtyFooter = false;
  }
}

// Remove widgets; the AF LOG matrix (sCell/sActiveCount/ptsCount), isRecording,
// isFollowing, mode and viewport are PRESERVED so a rebuild shows the last log.
// Only init() (boot) or the CLEAR button empties the data.
inline void teardown() {
  if (sPage) {
    lv_obj_del(sPage);
    sPage = nullptr;
  }
  sBuilt = false;
  sDirtyMode = sDirtyScroll = sDirtyActive = sDirtyFooter = false;
}

// Short tap: same action as the REC/STOP button (toggles capture, not mode).
inline void onTap() {
  if (!sBuilt) return;
  toggleRecording();
}

// 0.8 s hold: same action as the tabs (AFR -> IGN -> INJ -> TUNE -> AFR).
inline void onHold08s() {
  if (!sBuilt) return;
  selectMode((uint8_t)((sMode + 1U) % MODE_COUNT));
}

// ============================== ACCESSORS ==============================
inline bool isBuilt() { return sBuilt; }
inline bool isRecording() { return sRecording; }
inline bool isFollowing() { return sFollow; }
inline uint8_t mode() { return sMode; }
inline uint32_t ptsCount() { return sPtsCount; }

// Cells with >=1 sample for a mode (0..96). Sum over modes = activeCellsAll().
inline uint16_t activeCells(uint8_t m) { return (m < MODE_COUNT) ? sActiveCount[m] : 0U; }
inline uint16_t activeCellsAll() {
  return (uint16_t)(sActiveCount[0] + sActiveCount[1] + sActiveCount[2]);
}

// ============================== READ-ONLY ACCESSORS (OTA portal) ==============================
// 12 RPM rows x 8 TPS columns x 3 modes. These helpers never modify the matrix:
// they are used by 10_SG_OTA.h for the /aflog.json, /aflog.csv and HTML preview.
inline bool afCellValid(uint8_t row, uint8_t col) {
  return (row < AF_ROWS) && (col < AF_COLS);
}

inline float afCellAverage(uint8_t row, uint8_t col, uint8_t mode) {
  // MODE_TUNE (3) is view-only; it is not a matrix storage slot.
  if (!afCellValid(row, col) || (mode >= 3U)) return 0.0f;
  return sCell[row * AF_COLS + col][mode].average();
}

inline uint16_t afCellCount(uint8_t row, uint8_t col, uint8_t mode) {
  if (!afCellValid(row, col) || (mode >= 3U)) return 0U;
  return sCell[row * AF_COLS + col][mode].count;
}

// Total samples accumulated in one mode (sum of the 96 cell counts).
inline uint32_t afModeSampleCount(uint8_t mode) {
  if (mode >= MODE_COUNT) return 0UL;
  uint32_t total = 0;
  for (uint16_t i = 0; i < AF_CELLS; ++i) total += sCell[i][mode].count;
  return total;
}

inline uint16_t afModeActiveCells(uint8_t mode) {
  return (mode < MODE_COUNT) ? activeCells(mode) : 0U;
}

inline uint32_t afMatrixSampleCount() {
  return afModeSampleCount(0) + afModeSampleCount(1) + afModeSampleCount(2);
}

} // namespace sgPage6V2