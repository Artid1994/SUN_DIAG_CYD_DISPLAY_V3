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
 * RPM BUCKETS (12 rows, real-world bins; nearest bin, lower bin on tie)
 *   row 0:   1000
 *   row 1:   1500
 *   row 2:   2000
 *   row 3:   2500
 *   row 4:   3000
 *   row 5:   4000
 *   row 6:   5000
 *   row 7:   6000
 *   row 8:   7000
 *   row 9:   8000
 *   row 10:  9000
 *   row 11:  10000+ (rpm > 10000 clamped to row 11)
 *   kRpmBins[] holds the bin start values and rpmRow() maps the live rpm to the
 *   nearest bin: rpm <= (lo + hi) / 2 belongs to the lower bin (tie goes down),
 *   otherwise to the upper bin. The same function drives logging and
 *   FOLLOW/highlighting, so the active cell always matches the logged cell.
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
 *   top bar      y   0.. 23   (sgThemeV3::buildTopBar paints 320x24 incl. rule at 23)
 *   control strip y  25.. 47   tabs [AFR][IGN][INJ] left, [REC/STOP][FOLLOW][CLEAR] right
 *   matrix grid  y  50..218   TPS header 50..61, 8 visible rows 62..214 (19 px each),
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
 *   onHold08s()    cycle mode AFR -> IGN -> INJ -> AFR (same action as the tabs)
 *
 * PERFORMANCE: only the active cell label is refreshed every frame (1 label).
 * 64 labels on a scroll change, 96 on mode change / rebuild / CLEAR. Dirty flags
 * prevent per-frame full-grid refreshes. No label zoom/scaling transform.
 * Accumulation happens only in backgroundTick(); update() only paints.
 */

// Include order matters: 09_SG_Input.h includes 07_SG_UI_V2_ALL.h, and 07 includes
// 09 back. Processing 09 first lets the theme (sgThemeV3) be fully defined before
// 09's own code is compiled, matching the order used by main.cpp.
#include "09_SG_Input.h"        // pulls 07_SG_UI_V2_ALL.h (sgThemeV3) + project helpers
#include "07_SG_UI_V2_ALL.h"    // sgThemeV3::buildTopBar/updateTopBar, palette, rect/label/setText
#include "02_SG_BleClient.h"    // sgBleIsConnected()
#include "01_SG_Model.h"        // sgGauge: rpm (live display)/rpmFiltered/tps/afr/ignitionDeg/injectorMs
#include "00_SG_Config.h"       // project config / sgThemeMode

#include <stdint.h>
#include <string.h>
#include <stdio.h>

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
  MODE_COUNT = 3
};

// ============================== DATA ==============================
struct AfCell {
  float sum;      // running sum of samples
  uint16_t count; // number of samples
  inline float average() const { return (count > 0U) ? (sum / (float)count) : 0.0f; }
};

static AfCell sCell[AF_CELLS][MODE_COUNT];
static uint16_t sActiveCount[MODE_COUNT]; // cells with count > 0, per mode
static uint32_t sPtsCount;                // total recorded samples, all modes

// ============================== UI STATE ==============================
static lv_obj_t *sPage = nullptr;
static lv_obj_t *sCellLabel[AF_CELLS];
static lv_obj_t *sRowLabel[AF_ROWS];
static lv_obj_t *sHighlight = nullptr; // single border overlay for active cell

static lv_obj_t *sTabBtn[3];
static lv_obj_t *sTabLbl[3];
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

static sgThemeV3::TopBar sTopBar;

static uint8_t sMode = MODE_AFR;
static bool sRecording = true;
static bool sFollow = true;
static uint8_t sViewTop = 0;       // first visible RPM row (0..4)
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
    default:       return sgThemeV3::cyan();
  }
}

// Real-world RPM row starts (12 rows). Both logging and FOLLOW/highlighting
// use this same mapping so the active cell always matches the logged cell.
static const uint16_t kRpmBins[12] = { 1000, 1500, 2000, 2500, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000 };

inline uint8_t rpmRow(uint16_t rpm) {
  if (rpm <= kRpmBins[0]) return 0U; // 1000 and below (callers gate >= 1000)
  for (uint8_t r = 1U; r < AF_ROWS; ++r) {
    const uint16_t lo = kRpmBins[r - 1U];
    const uint16_t hi = kRpmBins[r];
    if (rpm <= hi) {
      // Nearest bin; exact midpoint tie goes to the lower bin.
      return (rpm <= (uint16_t)((lo + hi) / 2U)) ? (uint8_t)(r - 1U) : r;
    }
  }
  return 11U; // rpm > 10000 (and any unexpected high value) clamped to row 11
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
  const AfCell &ce = sCell[idx][sMode];
  char buf[12];
  if (ce.count == 0U) snprintf(buf, sizeof(buf), "--");
  else formatValue(sMode, ce.average(), buf, sizeof(buf));
  sgThemeV3::setText(sCellLabel[idx], buf);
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
  const bool has = (sActiveIdx != 0xFFFF);
  const uint8_t row = has ? (uint8_t)(sActiveIdx / AF_COLS) : 0U;
  const bool visible = has && (row >= sViewTop) && (row < (uint8_t)(sViewTop + 8U));
  if (!visible) {
    lv_obj_add_flag(sHighlight, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_obj_clear_flag(sHighlight, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_pos(sHighlight, 44 + (int)(sActiveIdx % AF_COLS) * 34, 62 + (int)row * 19);
  lv_obj_set_size(sHighlight, 34, 19);
  lv_obj_set_style_bg_opa(sHighlight, LV_OPA_20, LV_PART_MAIN);
  lv_obj_set_style_border_width(sHighlight, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(sHighlight, modeColor(sMode), LV_PART_MAIN);
}

inline void updateRowVisibility();

inline void refreshAll() {
  for (uint16_t i = 0; i < AF_CELLS; ++i) setCellText(i);
  updateRowVisibility();
  refreshControls();
  updateHighlight();
}

inline void refreshVisible() {
  updateRowVisibility();
  for (uint8_t r = sViewTop; r < (uint8_t)(sViewTop + 8U); ++r)
    for (uint8_t c = 0; c < AF_COLS; ++c) setCellText((uint16_t)r * AF_COLS + c);
}

inline void refreshActive() {
  if (sActiveIdx != 0xFFFF) setCellText(sActiveIdx);
}

// Only the 8 rows in the viewport may be drawable; rows 8-11 are created for
// scroll data but hidden so they cannot paint over the footer/off-screen.
inline void updateRowVisibility() {
  for (uint16_t i = 0; i < AF_CELLS; ++i) {
    const uint8_t row = (uint8_t)(i / AF_COLS);
    const bool show = (row >= sViewTop) && (row < (uint8_t)(sViewTop + 8U));
    if (show) lv_obj_clear_flag(sCellLabel[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(sCellLabel[i], LV_OBJ_FLAG_HIDDEN);
  }
  for (uint8_t r = 0; r < AF_ROWS; ++r) {
    const bool show = (r >= sViewTop) && (r < (uint8_t)(sViewTop + 8U));
    if (show) lv_obj_clear_flag(sRowLabel[r], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(sRowLabel[r], LV_OBJ_FLAG_HIDDEN);
  }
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
  for (uint8_t i = 0; i < 3U; ++i) styleTab(sTabBtn[i], sTabLbl[i], i == sMode, modeColor(i));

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
  sgThemeV3::rect(p, 0, 25, 320, 23, sgThemeV3::card(), LV_OPA_COVER, 0);

  sTabBtn[0] = makeButton(p, 4, 28, 54, 16, "AFR", sgThemeV3::cyan(), onTabEvent);
  sTabBtn[1] = makeButton(p, 62, 28, 54, 16, "IGN", sgThemeV3::amber(), onTabEvent);
  sTabBtn[2] = makeButton(p, 120, 28, 54, 16, "INJ", sgThemeV3::green(), onTabEvent);
  sRecBtn = makeButton(p, 180, 28, 40, 16, "REC", sgThemeV3::red(), onRecEvent);
  sFollowBtn = makeButton(p, 224, 28, 40, 16, "FOLLOW", sgThemeV3::green(), onFollowEvent);
  sClearBtn = makeButton(p, 268, 28, 48, 16, "CLEAR", sgThemeV3::amber(), onClearEvent);

  sTabLbl[0] = lv_obj_get_child(sTabBtn[0], 0);
  sTabLbl[1] = lv_obj_get_child(sTabBtn[1], 0);
  sTabLbl[2] = lv_obj_get_child(sTabBtn[2], 0);
  sRecLbl = lv_obj_get_child(sRecBtn, 0);
  sFollowLbl = lv_obj_get_child(sFollowBtn, 0);
  sClearLbl = lv_obj_get_child(sClearBtn, 0);

  lv_obj_set_user_data(sTabBtn[0], (void *)(intptr_t)MODE_AFR);
  lv_obj_set_user_data(sTabBtn[1], (void *)(intptr_t)MODE_IGN);
  lv_obj_set_user_data(sTabBtn[2], (void *)(intptr_t)MODE_INJ);
}

static void buildGrid(lv_obj_t *p) {
  // Panel + TPS header + row/column guides. Rows: 8 visible, 19 px each.
  sgThemeV3::rect(p, 0, 50, 320, 169, sgThemeV3::card(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 0, 50, 320, 12, sgThemeV3::cardSub(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 0, 61, 320, 1, sgThemeV3::border(), LV_OPA_60, 0);
  sgThemeV3::rect(p, 0, 62, 44, 152, sgThemeV3::cardSub(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 44, 62, 1, 152, sgThemeV3::border(), LV_OPA_60, 0);
  for (int i = 0; i <= 8; ++i)
    sgThemeV3::rect(p, 0, 62 + i * 19, 320, 1, sgThemeV3::border(), LV_OPA_40, 0);

  sgThemeV3::label(p, "RPM", 0, 51, 44, sgThemeV3::dim(), &lv_font_montserrat_10,
                   LV_TEXT_ALIGN_CENTER);
  static const char *tpsLabels[AF_COLS] = {"0", "5", "10", "20", "35", "50", "75", "100"};
  for (uint8_t c = 0; c < AF_COLS; ++c)
    sgThemeV3::label(p, tpsLabels[c], 44 + c * 34, 51, 34, sgThemeV3::text(),
                     &lv_font_montserrat_10, LV_TEXT_ALIGN_CENTER);

  // Row-start RPM labels for all 12 real-world buckets (only 8 on screen at once).
  // w=43 with center alignment fits every entry at montserrat_10 (max width
  // "1000"/"9000" = 4 chars, "10K+" = 4 chars), so no text is clipped/0px.
  static const char *rpmLabels[AF_ROWS] = {
    "1000", "1500", "2000", "2500", "3000", "4000", "5000", "6000",
    "7000", "8000", "9000", "10K+"
  };
  for (uint8_t r = 0; r < AF_ROWS; ++r)
    sRowLabel[r] = sgThemeV3::label(p, rpmLabels[r], 0, 62 + r * 19 + 4, 43,
                                   sgThemeV3::dim(), &lv_font_montserrat_10,
                                   LV_TEXT_ALIGN_CENTER);

  // 96 cell labels (one per matrix cell, current mode only)
  for (uint8_t r = 0; r < AF_ROWS; ++r)
    for (uint8_t c = 0; c < AF_COLS; ++c) {
      const uint16_t idx = (uint16_t)r * AF_COLS + c;
      sCellLabel[idx] = sgThemeV3::label(p, "", 44 + c * 34, 62 + r * 19 + 4, 34,
                                        sgThemeV3::text(), &lv_font_montserrat_10,
                                        LV_TEXT_ALIGN_CENTER);
    }

  // Active-cell border: one overlay object moved/resize, not 96 border styles.
  sHighlight = sgThemeV3::rect(p, 0, 62, 34, 19, lv_color_hex(0x000000), LV_OPA_20, 0);
  lv_obj_set_style_border_width(sHighlight, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(sHighlight, sgThemeV3::cyan(), LV_PART_MAIN);
  lv_obj_add_flag(sHighlight, LV_OBJ_FLAG_HIDDEN);
}

static void buildFooter(lv_obj_t *p) {
  sgThemeV3::rect(p, 0, 220, 320, 19, sgThemeV3::card(), LV_OPA_COVER, 0);
  sgThemeV3::rect(p, 0, 220, 320, 1, sgThemeV3::accent(), LV_OPA_40, 0);

  sRecDot = sgThemeV3::rect(p, 4, 224, 6, 6, sgThemeV3::green(), LV_OPA_COVER, 10000);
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

  if (live && rpm >= 1000U)
    snprintf(buf, sizeof(buf), "%u %.0f%%", (unsigned)rpm, sgGauge.tps);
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
  const uint8_t c = canShow ? tpsCol(sgGauge.tps) : 0xFF;
  const uint16_t idx = (r != 0xFF && c != 0xFF) ? (uint16_t)r * AF_COLS + c : 0xFFFF;

  if (idx != sActiveIdx) {
    sActiveIdx = idx;
    sDirtyActive = true;
    sDirtyFooter = true;
  }

  if (sFollow && r != 0xFF) {
    uint8_t top = (r > 3U) ? (uint8_t)(r - 3U) : 0U;
    if (top > 4U) top = 4U; // 12 rows - 8 visible
    if (top != sViewTop) {
      sViewTop = top;
      sDirtyScroll = true;
      sDirtyActive = true;
    }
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

  sgThemeV3::buildTopBar(sPage, "AF LOG", sTopBar);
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
  if (sViewTop > 4U) sViewTop = 0;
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
  const uint8_t c = tpsCol(sgGauge.tps);
  const uint16_t idx = (uint16_t)r * AF_COLS + c;

  AfCell &ce = sCell[idx][sMode];
  if (ce.count == 0U) sActiveCount[sMode]++;
  ce.sum += modeValue(sMode);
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
      refreshVisible(); // 64 labels (scrolled window)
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

  sgThemeV3::updateTopBar(sTopBar);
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
  memset(&sTopBar, 0, sizeof(sTopBar));
}

// Short tap: same action as the REC/STOP button (toggles capture, not mode).
inline void onTap() {
  if (!sBuilt) return;
  toggleRecording();
}

// 0.8 s hold: same action as the tabs (AFR -> IGN -> INJ -> AFR).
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
  if (!afCellValid(row, col) || (mode >= MODE_COUNT)) return 0.0f;
  return sCell[row * AF_COLS + col][mode].average();
}

inline uint16_t afCellCount(uint8_t row, uint8_t col, uint8_t mode) {
  if (!afCellValid(row, col) || (mode >= MODE_COUNT)) return 0U;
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