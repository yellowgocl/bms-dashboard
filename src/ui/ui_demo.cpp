// src/ui/ui_demo.cpp
//
// ant-bms-dashboard PC simulator: LVGL 9 main ride-gauge demo (320x240).
// Implements docs/01-PRD.md §1.4 (main ride-gauge page) and §2 (UI state machine).
//
// Architecture notes:
//   * Pure LVGL UI layer: src/ui/ does NOT include any ESP32 / BLE headers.
//   * Data: reads BmsData from src/model/bms_data.h via ui_demo_update().
//   * Animation: every changing numeric widget is driven by lv_anim_t toward
//     the latest target value (smooth chase, no value jumps).
//   * Pages: PAGE_HOME (default), PAGE_CELLS, PAGE_TEMP_ALERT; cross-fade on
//     switch (PAGE_FADE_MS, lv_anim_t); protection alerts force PAGE_TEMP_ALERT
//     with a red banner.
//
// Color convention (docs/01-PRD.md §1.3, "区分充/放电颜色"):
//   current > 0 (charge)   -> green  (#2ECC71)
//   current < 0 (discharge)-> orange (#F39C12)
//
// Build notes: LVGL 9 sources are external (third_party/lvgl by default, see
// tools/pc_sim/build_pc_sim.bat). lv_conf.h must enable the software renderer,
// RGB565 color format and the montserrat fonts referenced below. The LVGL
// integration points that could not be verified against headers (LVGL 9 sources
// are absent in this env) are marked TODO(LVGL).

#include "ui_demo.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Constants                                                          */
/* ------------------------------------------------------------------ */

#define SCREEN_W 320
#define SCREEN_H 240
#define STATUS_BAR_H 30

#define ANIM_TIME_MS 400   /* numeric value chase animation */
#define PAGE_FADE_MS 200   /* page cross-fade animation (docs/01-PRD.md §2.4: 200-400 ms) */

/* Color palette (high contrast, outdoor daylight per docs/00-BRIED.md §5). */
static const lv_color_t C_BG        = lv_color_hex(0x0E121A); /* screen bg              */
static const lv_color_t C_PANEL     = lv_color_hex(0x161C27); /* status bar bg          */
static const lv_color_t C_TEXT      = lv_color_hex(0xFFFFFF);
static const lv_color_t C_TEXT_DIM  = lv_color_hex(0x9AA5B1);
static const lv_color_t C_CHARGE    = lv_color_hex(0x2ECC71); /* 充电：正电流           */
static const lv_color_t C_DISCHARGE = lv_color_hex(0xF39C12); /* 放电：负电流           */
static const lv_color_t C_ALERT     = lv_color_hex(0xFF4444);

/* Rough range estimate (placeholder constants; tune per battery pack). */
#define EST_CAPACITY_AH 20.0f
#define EST_RANGE_KM_PER_AH 4.0f

/* Fonts: require LV_FONT_MONTSERRAT_48/28/14 enabled in %LVGL_ROOT%/lv_conf.h
 * (TODO: env has no LVGL sources yet; lv_conf.h is missing - see build script). */
static const lv_font_t * F_BIG   = &lv_font_montserrat_48;
static const lv_font_t * F_MED   = &lv_font_montserrat_28;
static const lv_font_t * F_SMALL = &lv_font_montserrat_14;

/* ------------------------------------------------------------------ */
/* UI state                                                           */
/* ------------------------------------------------------------------ */

typedef struct {
    lv_display_t * disp;
    lv_obj_t * screen[PAGE_COUNT];
    int cur_page;
    bool transitioning;
    int fade_ready_count;

    /* status bar (top of every page) */
    lv_obj_t * led_ble;
    lv_obj_t * lbl_ble;
    lv_obj_t * lbl_mos_chg;
    lv_obj_t * lbl_mos_dis;
    lv_obj_t * lbl_temp;
    lv_obj_t * lbl_range;

    /* home page big digits */
    lv_obj_t * lbl_power;
    lv_obj_t * lbl_current;
    lv_obj_t * lbl_voltage;
    lv_obj_t * lbl_soc;
    lv_obj_t * bar_soc;

    /* cells page */
    lv_obj_t * lbl_cells_count;
    lv_obj_t * lbl_spread;

    /* temp / alert page */
    lv_obj_t * lbl_alert_temp;
    lv_obj_t * lbl_alert_bits;
    lv_obj_t * banner_alert;
    lv_obj_t * lbl_banner;

    /* animated targets and last-displayed values */
    int32_t target_power;     /* W */
    int32_t target_current;   /* A */
    int32_t target_voltage;   /* 0.1 V units */
    int32_t target_soc;       /* percent */
    int32_t disp_power;
    int32_t disp_current;
    int32_t disp_voltage;
    int32_t disp_soc;

    bool ble_online;          /* simulated BLE link state (wired from provider later) */
} ui_t;

static ui_t s_ui;

/* ------------------------------------------------------------------ */
/* Animations (lv_anim_t)                                             */
/* ------------------------------------------------------------------ */

static void s_exec_power(lv_anim_t * a, int32_t v) {
    (void)a;
    s_ui.disp_power = v;
    lv_label_set_text_fmt(s_ui.lbl_power, "%d W", (int)v);
    lv_obj_set_style_text_color(s_ui.lbl_power,
                                v >= 0 ? C_CHARGE : C_DISCHARGE, 0);
}

static void s_exec_current(lv_anim_t * a, int32_t v) {
    (void)a;
    s_ui.disp_current = v;
    lv_label_set_text_fmt(s_ui.lbl_current, "%d A", (int)v);
    lv_obj_set_style_text_color(s_ui.lbl_current,
                                v >= 0 ? C_CHARGE : C_DISCHARGE, 0);
}

static void s_exec_voltage(lv_anim_t * a, int32_t v) {
    (void)a;
    s_ui.disp_voltage = v;
    int32_t vp = v >= 0 ? v : -v;
    lv_label_set_text_fmt(s_ui.lbl_voltage, "%d.%d V", vp / 10, vp % 10);
}

static void s_exec_soc(lv_anim_t * a, int32_t v) {
    (void)a;
    s_ui.disp_soc = v;
    lv_label_set_text_fmt(s_ui.lbl_soc, "%d%%", (int)v);
}

static void s_anim_power(int32_t end) {
    if (s_ui.disp_power == end) return;
    static lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_ui.lbl_power);
    lv_anim_set_values(&a, s_ui.disp_power, end);
    lv_anim_set_exec_cb(&a, s_exec_power);
    lv_anim_set_time(&a, ANIM_TIME_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

static void s_anim_current(int32_t end) {
    if (s_ui.disp_current == end) return;
    static lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_ui.lbl_current);
    lv_anim_set_values(&a, s_ui.disp_current, end);
    lv_anim_set_exec_cb(&a, s_exec_current);
    lv_anim_set_time(&a, ANIM_TIME_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

static void s_anim_voltage(int32_t end) { /* 0.1 V units */
    if (s_ui.disp_voltage == end) return;
    static lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_ui.lbl_voltage);
    lv_anim_set_values(&a, s_ui.disp_voltage, end);
    lv_anim_set_exec_cb(&a, s_exec_voltage);
    lv_anim_set_time(&a, ANIM_TIME_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

static void s_anim_soc(int32_t end) {
    if (s_ui.disp_soc == end) return;
    static lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_ui.lbl_soc);
    lv_anim_set_values(&a, s_ui.disp_soc, end);
    lv_anim_set_exec_cb(&a, s_exec_soc);
    lv_anim_set_time(&a, ANIM_TIME_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

/* ------------------------------------------------------------------ */
/* Page transitions (cross-fade, lv_anim_t on screen opacity)         */
/* ------------------------------------------------------------------ */

static void s_opa_exec(lv_anim_t * a, int32_t v) {
    lv_obj_set_style_opa((lv_obj_t *)lv_anim_get_var(a), (lv_opa_t)v, 0);
}

static void s_fade_ready(lv_anim_t * a) {
    (void)a;
    s_ui.fade_ready_count++;
    if (s_ui.fade_ready_count >= 2) {
        s_ui.transitioning = false;
    }
}

static void s_show_page(int page) {
    if (page < 0) page = PAGE_COUNT - 1;
    if (page >= PAGE_COUNT) page = 0;
    if (page == s_ui.cur_page || s_ui.transitioning) return;

    int prev = s_ui.cur_page;
    s_ui.transitioning = true;
    s_ui.fade_ready_count = 0;

    lv_obj_t * scr_prev = s_ui.screen[prev];
    lv_obj_t * scr_next = s_ui.screen[page];

    lv_disp_load_scr(s_ui.disp, scr_next); /* next screen drawn underneath, opa 0 */

    static lv_anim_t a_out;
    lv_anim_init(&a_out);
    lv_anim_set_var(&a_out, scr_prev);
    lv_anim_set_values(&a_out, 255, 0);
    lv_anim_set_exec_cb(&a_out, s_opa_exec);
    lv_anim_set_time(&a_out, PAGE_FADE_MS);
    lv_anim_set_path_cb(&a_out, lv_anim_path_ease_in_out);
    lv_anim_set_ready_cb(&a_out, s_fade_ready);
    lv_anim_start(&a_out);

    static lv_anim_t a_in;
    lv_anim_init(&a_in);
    lv_anim_set_var(&a_in, scr_next);
    lv_anim_set_values(&a_in, 0, 255);
    lv_anim_set_exec_cb(&a_in, s_opa_exec);
    lv_anim_set_time(&a_in, PAGE_FADE_MS);
    lv_anim_set_path_cb(&a_in, lv_anim_path_ease_in_out);
    lv_anim_set_ready_cb(&a_in, s_fade_ready);
    lv_anim_start(&a_in);

    s_ui.cur_page = page;
}

void ui_demo_page_next(void) { s_show_page(s_ui.cur_page + 1); }
void ui_demo_page_prev(void) { s_show_page(s_ui.cur_page - 1); }

/* ------------------------------------------------------------------ */
/* Page builders                                                      */
/* ------------------------------------------------------------------ */

static lv_obj_t * s_status_label(lv_obj_t * bar, int x, const char * text) {
    lv_obj_t * lbl = lv_label_create(bar);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, F_SMALL, 0);
    lv_obj_set_style_text_color(lbl, C_TEXT_DIM, 0);
    lv_obj_set_pos(lbl, x, 7);
    lv_obj_clear_flag(lbl, LV_OBJ_FLAG_SCROLLABLE);
    return lbl;
}

static void s_build_home(lv_obj_t * screen) {
    lv_obj_set_style_bg_color(screen, C_BG, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    /* ---------- status bar ---------- */
    lv_obj_t * bar = lv_obj_create(screen);
    lv_obj_set_size(bar, SCREEN_W, STATUS_BAR_H);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_style_bg_color(bar, C_PANEL, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    /* BLE: dot + label */
    s_ui.led_ble = lv_obj_create(bar);
    lv_obj_set_size(s_ui.led_ble, 10, 10);
    lv_obj_set_pos(s_ui.led_ble, 8, 10);
    lv_obj_set_style_radius(s_ui.led_ble, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_ui.led_ble, C_TEXT_DIM, 0);
    lv_obj_set_style_border_width(s_ui.led_ble, 0, 0);
    lv_obj_clear_flag(s_ui.led_ble, LV_OBJ_FLAG_SCROLLABLE);

    s_ui.lbl_ble = s_status_label(bar, 24, "BLE");

    /* MOS charge / discharge indicators */
    s_ui.lbl_mos_chg = s_status_label(bar, 100, "CHG");
    s_ui.lbl_mos_dis = s_status_label(bar, 140, "DIS");

    /* Max cell temperature */
    s_ui.lbl_temp = s_status_label(bar, 180, "Tmax -- °C");

    /* Estimated remaining capacity / range */
    s_ui.lbl_range = s_status_label(bar, 250, "≈ -- Ah / -- km");

    /* ---------- main digits ---------- */
    s_ui.lbl_power = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_power, "0 W");
    lv_obj_set_style_text_font(s_ui.lbl_power, F_BIG, 0);
    lv_obj_set_style_text_color(s_ui.lbl_power, C_TEXT, 0);
    lv_obj_set_size(s_ui.lbl_power, 300, 56);
    lv_obj_set_style_text_align(s_ui.lbl_power, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(s_ui.lbl_power, 0, 44);

    s_ui.lbl_current = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_current, "0 A");
    lv_obj_set_style_text_font(s_ui.lbl_current, F_MED, 0);
    lv_obj_set_size(s_ui.lbl_current, 300, 32);
    lv_obj_set_style_text_align(s_ui.lbl_current, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(s_ui.lbl_current, 0, 100);

    s_ui.lbl_voltage = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_voltage, "0.0 V");
    lv_obj_set_style_text_font(s_ui.lbl_voltage, F_MED, 0);
    lv_obj_set_style_text_color(s_ui.lbl_voltage, C_TEXT, 0);
    lv_obj_set_pos(s_ui.lbl_voltage, 12, 140);

    s_ui.lbl_soc = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_soc, "SOC 0%");
    lv_obj_set_style_text_font(s_ui.lbl_soc, F_MED, 0);
    lv_obj_set_style_text_color(s_ui.lbl_soc, C_TEXT, 0);
    lv_obj_set_pos(s_ui.lbl_soc, 12, 170);

    s_ui.bar_soc = lv_bar_create(screen);
    lv_bar_set_range(s_ui.bar_soc, 0, 100);
    lv_bar_set_value(s_ui.bar_soc, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_ui.bar_soc, C_CHARGE, LV_PART_INDICATOR);
    lv_obj_set_size(s_ui.bar_soc, 200, 12);
    lv_obj_set_pos(s_ui.bar_soc, 12, 196);
}

static void s_build_cells(lv_obj_t * screen) {
    lv_obj_set_style_bg_color(screen, C_BG, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * t = lv_label_create(screen);
    lv_label_set_text(t, "单体电压 (V)");
    lv_obj_set_style_text_font(t, F_MED, 0);
    lv_obj_set_style_text_color(t, C_TEXT, 0);
    lv_obj_set_pos(t, 12, STATUS_BAR_H + 8);

    s_ui.lbl_cells_count = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_cells_count, "串数: --S");
    lv_obj_set_style_text_font(s_ui.lbl_cells_count, F_MED, 0);
    lv_obj_set_style_text_color(s_ui.lbl_cells_count, C_TEXT, 0);
    lv_obj_set_pos(s_ui.lbl_cells_count, 12, STATUS_BAR_H + 36);

    s_ui.lbl_spread = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_spread, "压差: -- V");
    lv_obj_set_style_text_font(s_ui.lbl_spread, F_MED, 0);
    lv_obj_set_style_text_color(s_ui.lbl_spread, C_TEXT, 0);
    lv_obj_set_pos(s_ui.lbl_spread, 12, STATUS_BAR_H + 64);

    lv_obj_t * note = lv_label_create(screen);
    lv_label_set_text(note, "柱状图/分屏电压分布：LVGL 9 条图接口待接入 (TODO)");
    lv_obj_set_style_text_font(note, F_SMALL, 0);
    lv_obj_set_style_text_color(note, C_TEXT_DIM, 0);
    lv_obj_set_pos(note, 12, STATUS_BAR_H + 100);
}

static void s_build_temp(lv_obj_t * screen) {
    lv_obj_set_style_bg_color(screen, C_BG, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * t = lv_label_create(screen);
    lv_label_set_text(t, "温度与保护告警");
    lv_obj_set_style_text_font(t, F_MED, 0);
    lv_obj_set_style_text_color(t, C_TEXT, 0);
    lv_obj_set_pos(t, 12, STATUS_BAR_H + 8);

    s_ui.lbl_alert_temp = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_alert_temp, "最高电芯温度: -- °C");
    lv_obj_set_style_text_font(s_ui.lbl_alert_temp, F_MED, 0);
    lv_obj_set_style_text_color(s_ui.lbl_alert_temp, C_TEXT, 0);
    lv_obj_set_pos(s_ui.lbl_alert_temp, 12, STATUS_BAR_H + 36);

    s_ui.lbl_alert_bits = lv_label_create(screen);
    lv_label_set_text(s_ui.lbl_alert_bits, "告警位: 0x00000000");
    lv_obj_set_style_text_font(s_ui.lbl_alert_bits, F_MED, 0);
    lv_obj_set_style_text_color(s_ui.lbl_alert_bits, C_TEXT_DIM, 0);
    lv_obj_set_pos(s_ui.lbl_alert_bits, 12, STATUS_BAR_H + 64);

    /* Red alert banner (shown when BmsData.alerts != 0). */
    s_ui.banner_alert = lv_obj_create(screen);
    lv_obj_set_size(s_ui.banner_alert, 300, 44);
    lv_obj_set_pos(s_ui.banner_alert, 10, 116);
    lv_obj_set_style_bg_color(s_ui.banner_alert, C_ALERT, 0);
    lv_obj_set_style_radius(s_ui.banner_alert, 8, 0);
    lv_obj_set_style_border_width(s_ui.banner_alert, 0, 0);
    lv_obj_add_flag(s_ui.banner_alert, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_ui.banner_alert, LV_OBJ_FLAG_SCROLLABLE);

    s_ui.lbl_banner = lv_label_create(s_ui.banner_alert);
    lv_label_set_text(s_ui.lbl_banner,
                      "保护告警：过压 / 欠压 / 过流 / 过温 - 请检查电池包");
    lv_obj_set_style_text_color(s_ui.lbl_banner, C_TEXT, 0);
    lv_obj_set_align(s_ui.lbl_banner, LV_ALIGN_CENTER);
}

/* ------------------------------------------------------------------ */
/* Public API                                                         */
/* ------------------------------------------------------------------ */

void ui_demo_init(lv_display_t * disp) {
    memset(&s_ui, 0, sizeof(s_ui));
    s_ui.disp = disp;
    lv_display_set_default(disp);

    s_ui.screen[PAGE_HOME] = lv_obj_create(NULL);
    s_ui.screen[PAGE_CELLS] = lv_obj_create(NULL);
    s_ui.screen[PAGE_TEMP_ALERT] = lv_obj_create(NULL);

    s_ui.ble_online = true;

    s_build_home(s_ui.screen[PAGE_HOME]);
    s_build_cells(s_ui.screen[PAGE_CELLS]);
    s_build_temp(s_ui.screen[PAGE_TEMP_ALERT]);

    /* Non-home screens start transparent (invisible until faded in). */
    lv_obj_set_style_opa(s_ui.screen[PAGE_CELLS], LV_OPA_TRANSP, 0);
    lv_obj_set_style_opa(s_ui.screen[PAGE_TEMP_ALERT], LV_OPA_TRANSP, 0);

    s_ui.cur_page = PAGE_HOME;
    s_ui.transitioning = false;

    lv_disp_load_scr(disp, s_ui.screen[PAGE_HOME]);
}

void ui_demo_update(const BmsData * data) {
    if (!data) return;

    /* ---- animated numeric targets ---- */
    s_anim_power((int32_t)data->power);
    s_anim_current((int32_t)data->current);
    s_anim_voltage((int32_t)(data->voltage * 10.0f)); /* 0.1 V units */
    {
        int32_t soc = (int32_t)data->soc;
        if (soc < 0) soc = 0;
        if (soc > 100) soc = 100;
        s_anim_soc(soc);
        lv_bar_set_value(s_ui.bar_soc, soc, LV_ANIM_ON);
        lv_obj_set_style_bg_color(s_ui.bar_soc,
                                  data->current >= 0.0f ? C_CHARGE : C_DISCHARGE,
                                  LV_PART_INDICATOR);
    }

    /* ---- status bar ---- */
    lv_obj_set_style_bg_color(s_ui.led_ble,
                              s_ui.ble_online ? C_CHARGE : C_TEXT_DIM, 0);
    lv_obj_set_style_text_color(s_ui.lbl_mos_chg,
                                data->mosCharge ? C_CHARGE : C_TEXT_DIM, 0);
    lv_obj_set_style_text_color(s_ui.lbl_mos_dis,
                                data->mosDischarge ? C_DISCHARGE : C_TEXT_DIM, 0);

    float tmax = 0.0f;
    if (data->tempCount > 0) {
        tmax = data->temps[0];
        for (int i = 1; i < data->tempCount; i++) {
            if (data->temps[i] > tmax) tmax = data->temps[i];
        }
    }
    lv_label_set_text_fmt(s_ui.lbl_temp, "Tmax %.0f °C", tmax);

    float ah = data->soc / 100.0f * EST_CAPACITY_AH;
    float km = ah * EST_RANGE_KM_PER_AH;
    lv_label_set_text_fmt(s_ui.lbl_range, "≈ %.0f Ah / %.0f km", ah, km);

    /* ---- cells page ---- */
    lv_label_set_text_fmt(s_ui.lbl_cells_count, "串数: %dS", data->cellCount);
    lv_label_set_text_fmt(s_ui.lbl_spread, "压差: %.2f V", data->voltageSpread);

    /* ---- temp / alert page ---- */
    lv_label_set_text_fmt(s_ui.lbl_alert_temp, "最高电芯温度: %.0f °C", tmax);
    lv_label_set_text_fmt(s_ui.lbl_alert_bits, "告警位: 0x%08lX",
                          (unsigned long)data->alerts);

    if (data->alerts != 0) {
        lv_obj_clear_flag(s_ui.banner_alert, LV_OBJ_FLAG_HIDDEN);
        if (s_ui.cur_page != PAGE_TEMP_ALERT) {
            s_show_page(PAGE_TEMP_ALERT); /* alert forces alert page (PRD §2.3) */
        }
    } else {
        lv_obj_add_flag(s_ui.banner_alert, LV_OBJ_FLAG_HIDDEN);
    }
}

void ui_demo_quit(void) {
    lv_deinit();
}
