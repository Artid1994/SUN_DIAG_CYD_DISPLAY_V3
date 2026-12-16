#pragma once
/*
  07A_SG_BootAnimation.h
  SUN DIAG GAUGE - Fast Minimal Wireless Portable HUD Boot

  LVGL 8.3 native lv_anim_t only. Non-blocking: no delay()/while loop here.
  Total handoff is 3000 ms: line/wordmark/copy/progress finish before the
  final 400 ms content fade to Page 1 V2 (sgPage1V2::build).

  Dynamic palette is selected from sgThemeMode (0..4) directly; no dependency
  on sgThemeV3 include order. Typography: 48px wordmark, 18px subtitle, 12px
  credit. No tachometer, no fake ECU/BLE/GPS/system checks, no transform_zoom.

  Public API is preserved:
    sgBoot11Active / sgBoot11FinishPending / sgBoot11Page1FirstFramePending
    sgBtBootAnimationActive()
    sgUiPlayBootAnimation()
    sgUiBootAnimationTask()
    sgBoot11DeleteAnimations()
*/

static bool sgBoot11Active = false;
static bool sgBoot11FinishPending = false;
static bool sgBoot11Page1FirstFramePending = false;

static lv_obj_t *sgBoot11Screen = nullptr;
static lv_obj_t *sgBoot11Content = nullptr;
static lv_obj_t *sgBoot11Line = nullptr;
static lv_obj_t *sgBoot11Sun = nullptr;
static lv_obj_t *sgBoot11Diag = nullptr;
static lv_obj_t *sgBoot11Subtitle = nullptr;
static lv_obj_t *sgBoot11Credit = nullptr;
static lv_obj_t *sgBoot11BarTrack = nullptr;
static lv_obj_t *sgBoot11BarFill = nullptr;

static lv_obj_t *sgBoot11Rect(lv_obj_t *parent, int x, int y, int w, int h,
                             lv_color_t color, int radius = 0) {
  lv_obj_t *obj = lv_obj_create(parent);
  lv_obj_remove_style_all(obj);
  lv_obj_set_pos(obj, x, y);
  lv_obj_set_size(obj, w, h);
  lv_obj_set_style_bg_color(obj, color, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(obj, radius, LV_PART_MAIN);
  lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
  return obj;
}

static lv_obj_t *sgBoot11Label(lv_obj_t *parent, const char *text,
                              const lv_font_t *font, lv_color_t color,
                              int x, int y, int w, bool center) {
  lv_obj_t *label = lv_label_create(parent);
  lv_label_set_text(label, text);
  lv_obj_set_pos(label, x, y);
  lv_obj_set_width(label, w);
  lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
  lv_obj_set_style_text_align(label,
      center ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
  lv_obj_clear_flag(label, LV_OBJ_FLAG_SCROLLABLE);
  return label;
}

/* Measured with lv_txt_get_size(); width is a floor, never clips the text. */
static lv_point_t sgBoot11Measure(const char *text, const lv_font_t *font,
                                 lv_coord_t letter_space) {
  lv_point_t size = {0, 0};
  lv_txt_get_size(&size, text, font, letter_space, 0, LV_COORD_MAX,
                  LV_TEXT_FLAG_NONE);
  return size;
}

/* ---------- Native animation callbacks ---------- */

static void sgBoot11AnimOpa(void *var, int32_t value) {
  lv_obj_set_style_opa((lv_obj_t *)var, (lv_opa_t)value, LV_PART_MAIN);
}

static void sgBoot11AnimX(void *var, int32_t value) {
  lv_obj_set_x((lv_obj_t *)var, (lv_coord_t)value);
}

static void sgBoot11AnimY(void *var, int32_t value) {
  lv_obj_set_y((lv_obj_t *)var, (lv_coord_t)value);
}

static void sgBoot11AnimWidth(void *var, int32_t value) {
  lv_obj_set_width((lv_obj_t *)var, (lv_coord_t)value);
}

static void sgBoot11AnimFinished(lv_anim_t *) {
  sgBoot11FinishPending = true;
}

static void sgBoot11StartAnim(lv_obj_t *obj,
                              lv_anim_exec_xcb_t exec,
                              int32_t from,
                              int32_t to,
                              uint32_t timeMs,
                              uint32_t delayMs,
                              lv_anim_path_cb_t path = lv_anim_path_ease_in_out,
                              uint16_t repeatCount = 0,
                              uint32_t repeatDelayMs = 0,
                              lv_anim_ready_cb_t ready = nullptr) {
  lv_anim_t anim;
  lv_anim_init(&anim);
  lv_anim_set_var(&anim, obj);
  lv_anim_set_exec_cb(&anim, exec);
  lv_anim_set_values(&anim, from, to);
  lv_anim_set_time(&anim, timeMs);
  lv_anim_set_delay(&anim, delayMs);
  lv_anim_set_path_cb(&anim, path);
  lv_anim_set_repeat_count(&anim, repeatCount);
  lv_anim_set_repeat_delay(&anim, repeatDelayMs);
  if (ready) lv_anim_set_ready_cb(&anim, ready);
  lv_anim_start(&anim);
}

static void sgBoot11AnimDel(lv_obj_t *obj) {
  if (obj) lv_anim_del(obj, nullptr);
}

/* Delete every animation before Page 1 rebuild; no dangling animation vars. */
static void sgBoot11DeleteAnimations() {
  sgBoot11AnimDel(sgBoot11Line);
  sgBoot11AnimDel(sgBoot11Sun);
  sgBoot11AnimDel(sgBoot11Diag);
  sgBoot11AnimDel(sgBoot11Subtitle);
  sgBoot11AnimDel(sgBoot11Credit);
  sgBoot11AnimDel(sgBoot11BarFill);
  sgBoot11AnimDel(sgBoot11Content);
}

/* ---------- Public Boot API ---------- */

static bool sgBtBootAnimationActive() {
  return sgBoot11Active;
}

static void sgUiPlayBootAnimation() {
  if (!sgLvReady || sgBoot11Active) return;

  lv_color_t bg = lv_color_hex(0x05070A);
  lv_color_t sunCol = lv_color_hex(0xFFB800);
  lv_color_t diagCol = lv_color_hex(0xEAF4FC);
  lv_color_t accentCol = lv_color_hex(0x00E676);
  lv_color_t dimCol = lv_color_hex(0x8AA0B2);
  lv_color_t trackCol = lv_color_hex(0x1F2937);

  switch (sgThemeMode) {
    case 2:  /* DAY */
      bg = lv_color_hex(0xF1F5F9);
      sunCol = lv_color_hex(0xB45309);
      diagCol = lv_color_hex(0x0F172A);
      accentCol = lv_color_hex(0x087A2D);
      dimCol = lv_color_hex(0x475569);
      trackCol = lv_color_hex(0xCBD5E1);
      break;
    case 3:  /* RACING */
      bg = lv_color_hex(0x070506);
      sunCol = lv_color_hex(0xFF2A3C);
      diagCol = lv_color_hex(0xFFFFFF);
      accentCol = lv_color_hex(0xFF2A3C);
      dimCol = lv_color_hex(0xB08A92);
      trackCol = lv_color_hex(0x2A1418);
      break;
    case 4:  /* NEON */
      bg = lv_color_hex(0x040812);
      sunCol = lv_color_hex(0x00E5FF);
      diagCol = lv_color_hex(0xE0F2FE);
      accentCol = lv_color_hex(0x00E676);
      dimCol = lv_color_hex(0x67E8F9);
      trackCol = lv_color_hex(0x142238);
      break;
    default: /* AUTO=0 / NIGHT=1 */
      bg = lv_color_hex(0x05070A);
      sunCol = lv_color_hex(0xFFB800);
      diagCol = lv_color_hex(0xEAF4FC);
      accentCol = lv_color_hex(0x00E676);
      dimCol = lv_color_hex(0x8AA0B2);
      trackCol = lv_color_hex(0x1F2937);
      break;
  }

  sgBoot11Active = true;
  sgBoot11FinishPending = false;

  sgBoot11Screen = lv_scr_act();
  lv_obj_clean(sgBoot11Screen);
  lv_obj_clear_flag(sgBoot11Screen, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(sgBoot11Screen, bg, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sgBoot11Screen, LV_OPA_COVER, LV_PART_MAIN);

  sgBoot11Content = lv_obj_create(sgBoot11Screen);
  lv_obj_remove_style_all(sgBoot11Content);
  lv_obj_set_size(sgBoot11Content, 320, 240);
  lv_obj_set_pos(sgBoot11Content, 0, 0);
  lv_obj_clear_flag(sgBoot11Content, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_opa(sgBoot11Content, 255, LV_PART_MAIN);

  /* 3px accent line: 2 -> 280 px, centered on x=160, y=112. */
  sgBoot11Line = sgBoot11Rect(sgBoot11Content, 159, 112, 2, 3, accentCol, 0);
  lv_obj_set_style_opa(sgBoot11Line, 0, LV_PART_MAIN);

  /* 48px wordmark: SUN/DIAG slide 62 -> 54 and fade 350..1150 ms. */
  lv_point_t sunSize = sgBoot11Measure("SUN", &lv_font_montserrat_48, 0);
  lv_point_t diagSize = sgBoot11Measure("DIAG", &lv_font_montserrat_48, 0);
  const int sunW = (sunSize.x > 116) ? sunSize.x : 116;
  const int diagW = (diagSize.x > 136) ? diagSize.x : 136;

  sgBoot11Sun = sgBoot11Label(sgBoot11Content, "SUN",
                             &lv_font_montserrat_48, sunCol,
                             36, 62, sunW, false);
  sgBoot11Diag = sgBoot11Label(sgBoot11Content, "DIAG",
                              &lv_font_montserrat_48, diagCol,
                              156, 62, diagW, false);
  lv_obj_set_style_opa(sgBoot11Sun, 0, LV_PART_MAIN);
  lv_obj_set_style_opa(sgBoot11Diag, 0, LV_PART_MAIN);

  /* 18px subtitle, 12px credit; requested letter spacing. */
  sgBoot11Subtitle = sgBoot11Label(sgBoot11Content, "WIRELESS SMART GAUGE",
                                  &lv_font_montserrat_18, accentCol,
                                  6, 124, 308, true);
  lv_obj_set_style_text_letter_space(sgBoot11Subtitle, 1, LV_PART_MAIN);
  lv_obj_set_style_opa(sgBoot11Subtitle, 0, LV_PART_MAIN);

  sgBoot11Credit = sgBoot11Label(sgBoot11Content, "GITHUB.COM/ARTID1994",
                                &lv_font_montserrat_12, dimCol,
                                10, 152, 300, true);
  lv_obj_set_style_text_letter_space(sgBoot11Credit, 2, LV_PART_MAIN);
  lv_obj_set_style_opa(sgBoot11Credit, 0, LV_PART_MAIN);

  /* 240x4 track + single accent fill, width 1 -> 240 from 1200..2550 ms. */
  sgBoot11BarTrack = sgBoot11Rect(sgBoot11Content, 40, 178, 240, 4, trackCol, 2);
  sgBoot11BarFill = sgBoot11Rect(sgBoot11Content, 40, 178, 1, 4, accentCol, 2);

  /* 0..700 ms: line expands outward and fades in. */
  sgBoot11StartAnim(sgBoot11Line, sgBoot11AnimX, 159, 20, 700, 0,
                    lv_anim_path_ease_in_out);
  sgBoot11StartAnim(sgBoot11Line, sgBoot11AnimWidth, 2, 280, 700, 0,
                    lv_anim_path_ease_in_out);
  sgBoot11StartAnim(sgBoot11Line, sgBoot11AnimOpa, 0, 255, 700, 0,
                    lv_anim_path_ease_out);

  /* 350..1150 ms: wordmark upward slide + fade. */
  sgBoot11StartAnim(sgBoot11Sun, sgBoot11AnimY, 62, 54, 800, 350,
                    lv_anim_path_ease_out);
  sgBoot11StartAnim(sgBoot11Sun, sgBoot11AnimOpa, 0, 255, 800, 350,
                    lv_anim_path_ease_out);
  sgBoot11StartAnim(sgBoot11Diag, sgBoot11AnimY, 62, 54, 800, 350,
                    lv_anim_path_ease_out);
  sgBoot11StartAnim(sgBoot11Diag, sgBoot11AnimOpa, 0, 255, 800, 350,
                    lv_anim_path_ease_out);

  /* 550..1250 ms subtitle; 750..1350 ms credit. */
  sgBoot11StartAnim(sgBoot11Subtitle, sgBoot11AnimOpa, 0, 255, 700, 550,
                    lv_anim_path_ease_out);
  sgBoot11StartAnim(sgBoot11Credit, sgBoot11AnimOpa, 0, 255, 600, 750,
                    lv_anim_path_ease_out);

  /* 1200..2550 ms: one smooth accent progress fill. */
  sgBoot11StartAnim(sgBoot11BarFill, sgBoot11AnimWidth, 1, 240, 1350, 1200,
                    lv_anim_path_ease_in_out);

  /* 2600..3000 ms: content fade and Page 1 V2 handoff. */
  sgBoot11StartAnim(sgBoot11Content, sgBoot11AnimOpa, 255, 0, 400, 2600,
                    lv_anim_path_ease_in_out, 0, 0, sgBoot11AnimFinished);
}

/*
  Call once per main loop before sgUiTask().
  The actual Page 1 V2 rebuild occurs outside the LVGL animation callback.
*/
static void sgUiBootAnimationTask() {
  if (!sgBoot11Active || !sgBoot11FinishPending) return;

  sgBoot11FinishPending = false;
  sgBoot11DeleteAnimations();

  sgPage = SG_PAGE_GAUGE;  /* Page 1 V2 via sgLvBuildPage()/sgPage1V2::build */
  sgLvNeedBuild = true;
  sgLvBuildPage();
  sgLvUpdateCommon();
  sgLvUpdateGauge(millis());

  sgBoot11Active = false;
  sgBoot11Page1FirstFramePending = true;
  sgBoot11Screen = nullptr;
  sgBoot11Content = nullptr;
  sgBoot11Line = nullptr;
  sgBoot11Sun = sgBoot11Diag = nullptr;
  sgBoot11Subtitle = sgBoot11Credit = nullptr;
  sgBoot11BarTrack = sgBoot11BarFill = nullptr;
}