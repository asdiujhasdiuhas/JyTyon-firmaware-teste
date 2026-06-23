// ============================================================
//  screen_energy.c — Energy & Water charts
// ============================================================
#include "screen_energy.h"
#include "ui_theme.h"
#include "widget_charts.h"
#include "device_manager.h"
#include "event_bus.h"
#include "lvgl.h"
#include <stdio.h>

static lv_obj_t *s_screen      = NULL;
static lv_obj_t *s_bar_chart   = NULL;
static lv_obj_t *s_donut_chart = NULL;
static lv_obj_t *s_line_chart  = NULL;
static lv_obj_t *s_power_hero  = NULL;
static lv_obj_t *s_water_lbl   = NULL;

// ---- Async update ------------------------------------------
static void do_update(void *arg)
{
    const energy_data_t *e = device_manager_get_energy();
    const water_data_t  *w = device_manager_get_water();

    if (s_power_hero) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.1f kWh", e->energy_kwh_today);
        lv_label_set_text(s_power_hero, buf);
    }

    if (s_bar_chart)
        widget_bar_chart_update(s_bar_chart, e->energy_kwh, 7);

    if (s_donut_chart) {
        float pcts[5] = {
            e->pct_lights, e->pct_plugs, e->pct_tv,
            e->pct_ac, e->pct_other
        };
        widget_donut_chart_update(s_donut_chart, pcts);
    }

    if (s_water_lbl) {
        char buf[48];
        snprintf(buf, sizeof(buf), "%.0f L hoje  |  %.0f L semana",
                 w->liters_today, w->liters_week);
        lv_label_set_text(s_water_lbl, buf);
    }
}

static void on_energy_updated(event_id_t id, const void *p, void *ctx)
{
    lv_async_call(do_update, NULL);
}

static void on_water_updated(event_id_t id, const void *p, void *ctx)
{
    lv_async_call(do_update, NULL);
}

// ---- Build -------------------------------------------------
lv_obj_t *screen_energy_create(void)
{
    s_screen = lv_obj_create(NULL);
    lv_obj_add_style(s_screen, &g_style_screen, 0);
    lv_obj_set_scroll_dir(s_screen, LV_DIR_VER);

    // ---- Hero: kWh today ----
    lv_obj_t *hero_card = ui_create_card(s_screen, LV_PCT(100), 80);
    lv_obj_align(hero_card, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(hero_card, C_BG_ELEVATED, 0);

    lv_obj_t *hero_title = lv_label_create(hero_card);
    lv_label_set_text(hero_title, "Hoje");
    lv_obj_set_style_text_color(hero_title, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(hero_title, FONT_LABEL, 0);
    lv_obj_align(hero_title, LV_ALIGN_LEFT_MID, 0, -12);

    s_power_hero = lv_label_create(hero_card);
    lv_label_set_text(s_power_hero, "-- kWh");
    lv_obj_set_style_text_color(s_power_hero, C_ACCENT_AMBER, 0);
    lv_obj_set_style_text_font(s_power_hero, FONT_HERO, 0);
    lv_obj_align(s_power_hero, LV_ALIGN_LEFT_MID, 0, 12);

    // Water chip (top right of hero)
    lv_obj_t *water_card = lv_obj_create(hero_card);
    lv_obj_set_size(water_card, 140, 44);
    lv_obj_align(water_card, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(water_card, C_ACCENT_BLUE, 0);
    lv_obj_set_style_bg_opa(water_card, LV_OPA_20, 0);
    lv_obj_set_style_radius(water_card, RADIUS_CHIP, 0);
    lv_obj_set_style_border_color(water_card, C_ACCENT_BLUE, 0);
    lv_obj_set_style_border_width(water_card, 1, 0);
    lv_obj_set_style_pad_all(water_card, 4, 0);
    lv_obj_clear_flag(water_card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *water_title = lv_label_create(water_card);
    lv_label_set_text(water_title, LV_SYMBOL_LOOP " Água");
    lv_obj_set_style_text_color(water_title, C_ACCENT_BLUE, 0);
    lv_obj_set_style_text_font(water_title, FONT_SMALL, 0);
    lv_obj_align(water_title, LV_ALIGN_TOP_MID, 0, 0);

    s_water_lbl = lv_label_create(water_card);
    lv_label_set_text(s_water_lbl, "-- L");
    lv_obj_set_style_text_color(s_water_lbl, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(s_water_lbl, FONT_SMALL, 0);
    lv_obj_align(s_water_lbl, LV_ALIGN_BOTTOM_MID, 0, 0);

    // ---- Bar chart ----
    static float dummy_kwh[7] = {3.2f, 4.1f, 2.8f, 5.0f, 3.7f, 4.5f, 2.1f};
    static const char *day_labels[] = {
        "Seg","Ter","Qua","Qui","Sex","Sab","Dom"
    };
    s_bar_chart = widget_bar_chart_create(
        s_screen, LV_PCT(100), 200,
        dummy_kwh, 7, day_labels);
    lv_obj_align(s_bar_chart, LV_ALIGN_TOP_MID, 0, 90);

    // ---- Donut chart ----
    static float dummy_pct[5] = {25, 30, 20, 15, 10};
    s_donut_chart = widget_donut_chart_create(
        s_screen, LV_PCT(100), 200, dummy_pct);
    lv_obj_align(s_donut_chart, LV_ALIGN_TOP_MID, 0, 300);

    // ---- Line chart ----
    static float dummy_line[24] = {
        100, 120, 90, 300, 450, 600, 800, 750,
        700, 650, 600, 580, 900, 1200, 1100, 1000,
        950, 850, 750, 600, 500, 400, 300, 200
    };
    s_line_chart = widget_line_chart_create(
        s_screen, LV_PCT(100), 180, dummy_line, 24);
    lv_obj_align(s_line_chart, LV_ALIGN_TOP_MID, 0, 510);

    // Subscribe to updates
    event_bus_subscribe(EVT_ENERGY_UPDATED, on_energy_updated, NULL);
    event_bus_subscribe(EVT_WATER_UPDATED,  on_water_updated,  NULL);

    // Pull current data immediately
    do_update(NULL);

    return s_screen;
}

void screen_energy_destroy(void)
{
    s_screen = s_bar_chart = s_donut_chart = NULL;
    s_line_chart = s_power_hero = s_water_lbl = NULL;
}
