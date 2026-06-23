// ============================================================
//  screen_home.c — Dashboard screen
// ============================================================
#include "screen_home.h"
#include "ui_theme.h"
#include "ui_main.h"
#include "widget_device_card.h"
#include "device_manager.h"
#include "mqtt_manager.h"
#include "event_bus.h"
#include "event_types.h"
#include "lvgl.h"
#include <stdio.h>
#include <time.h>

// ---- Screen state ------------------------------------------
static lv_obj_t *s_screen    = NULL;
static lv_obj_t *s_clock_lbl = NULL;
static lv_obj_t *s_date_lbl  = NULL;
static lv_obj_t *s_power_lbl = NULL;
static lv_obj_t *s_wifi_dot  = NULL;
static lv_obj_t *s_mqtt_dot  = NULL;
static lv_timer_t *s_clock_timer = NULL;

// ---- Status bar --------------------------------------------
static void build_status_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_set_size(bar, LV_PCT(100), 36);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    // WiFi indicator
    lv_obj_t *wifi_lbl = lv_label_create(bar);
    lv_label_set_text(wifi_lbl, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_color(wifi_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(wifi_lbl, FONT_BODY, 0);
    lv_obj_align(wifi_lbl, LV_ALIGN_LEFT_MID, 0, 0);

    s_wifi_dot = ui_create_status_dot(bar, false);
    lv_obj_align_to(s_wifi_dot, wifi_lbl, LV_ALIGN_OUT_RIGHT_MID, 4, 0);

    // MQTT indicator
    lv_obj_t *mqtt_lbl = lv_label_create(bar);
    lv_label_set_text(mqtt_lbl, "MQTT");
    lv_obj_set_style_text_color(mqtt_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(mqtt_lbl, FONT_SMALL, 0);
    lv_obj_align_to(mqtt_lbl, s_wifi_dot, LV_ALIGN_OUT_RIGHT_MID, 12, 0);

    s_mqtt_dot = ui_create_status_dot(bar, false);
    lv_obj_align_to(s_mqtt_dot, mqtt_lbl, LV_ALIGN_OUT_RIGHT_MID, 4, 0);

    // Clock (right side)
    s_clock_lbl = lv_label_create(bar);
    lv_label_set_text(s_clock_lbl, "00:00");
    lv_obj_set_style_text_color(s_clock_lbl, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(s_clock_lbl, FONT_HEADING, 0);
    lv_obj_align(s_clock_lbl, LV_ALIGN_RIGHT_MID, 0, 0);
}

// ---- Summary energy card -----------------------------------
static void build_energy_summary(lv_obj_t *parent)
{
    lv_obj_t *card = ui_create_card(parent, LV_PCT(100), 72);
    lv_obj_align(card, LV_ALIGN_TOP_MID, 0, 44);
    lv_obj_set_style_bg_color(card, C_BG_ELEVATED, 0);

    // Lightning icon
    lv_obj_t *icon = lv_label_create(card);
    lv_label_set_text(icon, LV_SYMBOL_CHARGE);
    lv_obj_set_style_text_color(icon, C_ACCENT_AMBER, 0);
    lv_obj_set_style_text_font(icon, FONT_DISPLAY, 0);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, 8, 0);

    // Power value
    s_power_lbl = lv_label_create(card);
    lv_label_set_text(s_power_lbl, "--- W");
    lv_obj_set_style_text_color(s_power_lbl, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(s_power_lbl, FONT_DISPLAY, 0);
    lv_obj_align_to(s_power_lbl, icon, LV_ALIGN_OUT_RIGHT_MID, 12, 0);

    lv_obj_t *sub = lv_label_create(card);
    lv_label_set_text(sub, "Consumo atual");
    lv_obj_set_style_text_color(sub, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(sub, FONT_SMALL, 0);
    lv_obj_align_to(sub, s_power_lbl, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 2);

    // Date label
    s_date_lbl = lv_label_create(card);
    lv_label_set_text(s_date_lbl, "...");
    lv_obj_set_style_text_color(s_date_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(s_date_lbl, FONT_SMALL, 0);
    lv_obj_align(s_date_lbl, LV_ALIGN_RIGHT_MID, -8, 0);
}

// ---- Navigation tab bar ------------------------------------
static void build_nav_bar(lv_obj_t *parent)
{
    typedef struct { const char *icon; const char *label; ui_screen_t scr; } nav_item_t;
    static const nav_item_t items[] = {
        { LV_SYMBOL_HOME,     "Home",       SCR_HOME     },
        { LV_SYMBOL_SETTINGS, "Disp.",      SCR_DEVICES  },
        { LV_SYMBOL_CHARGE,   "Energia",    SCR_ENERGY   },
        { LV_SYMBOL_POWER,    "Controles",  SCR_CONTROLS },
        { LV_SYMBOL_EDIT,     "Config.",    SCR_SETTINGS },
    };
    const int N = sizeof(items) / sizeof(items[0]);

    lv_obj_t *nav = lv_obj_create(parent);
    lv_obj_set_size(nav, LV_PCT(100), 56);
    lv_obj_align(nav, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(nav, C_BG_ELEVATED, 0);
    lv_obj_set_style_bg_opa(nav, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(nav, C_BORDER, 0);
    lv_obj_set_style_border_width(nav, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(nav, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_radius(nav, 0, 0);
    lv_obj_set_style_pad_all(nav, 0, 0);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);

    lv_coord_t btn_w = DISPLAY_WIDTH / N;

    for (int i = 0; i < N; i++) {
        lv_obj_t *btn = lv_btn_create(nav);
        lv_obj_set_size(btn, btn_w, 56);
        lv_obj_set_pos(btn, i * btn_w, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_set_style_radius(btn, 0, 0);
        lv_obj_set_style_border_width(btn, 0, 0);

        lv_obj_t *flex = lv_obj_create(btn);
        lv_obj_set_size(flex, btn_w, 56);
        lv_obj_center(flex);
        lv_obj_set_style_bg_opa(flex, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(flex, 0, 0);
        lv_obj_set_style_pad_all(flex, 0, 0);
        lv_obj_set_flex_flow(flex, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(flex, LV_FLEX_ALIGN_CENTER,
                              LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

        lv_obj_t *icon_lbl = lv_label_create(flex);
        lv_label_set_text(icon_lbl, items[i].icon);
        bool active = (items[i].scr == SCR_HOME);
        lv_obj_set_style_text_color(icon_lbl,
            active ? C_ACCENT_BLUE : C_TEXT_DISABLED, 0);
        lv_obj_set_style_text_font(icon_lbl, FONT_LABEL, 0);

        lv_obj_t *lbl = lv_label_create(flex);
        lv_label_set_text(lbl, items[i].label);
        lv_obj_set_style_text_color(lbl,
            active ? C_ACCENT_BLUE : C_TEXT_DISABLED, 0);
        lv_obj_set_style_text_font(lbl, FONT_SMALL, 0);

        // Store target screen in btn user_data
        lv_obj_set_user_data(btn, (void *)(intptr_t)items[i].scr);
        lv_obj_add_event_cb(btn, [](lv_event_t *e) {
            ui_screen_t target = (ui_screen_t)(intptr_t)
                                 lv_obj_get_user_data(lv_event_get_target(e));
            ui_navigate_to(target);
        }, LV_EVENT_CLICKED, NULL);
    }
}

// ---- Favourite device cards --------------------------------
static void build_favorite_cards(lv_obj_t *parent)
{
    lv_obj_t *title = lv_label_create(parent);
    lv_label_set_text(title, "Dispositivos");
    lv_obj_set_style_text_color(title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(title, FONT_HEADING, 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 128);

    // Scrollable horizontal row of favorite cards
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_PCT(100), 140);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 156);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_set_style_pad_column(row, CARD_GAP, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START,
                           LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scroll_dir(row, LV_DIR_HOR);
    lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);

    uint8_t idx = 0;
    device_t *dev;
    // Show first 6 devices (or those marked favorite)
    while ((dev = device_manager_get_by_index(idx++)) != NULL) {
        if (idx > 6 && !dev->favorite) continue;
        if (idx > 12) break;
        widget_device_card_create(row, dev, 140, 120);
    }

    // Quick relay button (always visible)
    lv_obj_t *relay_card = ui_create_card(parent, LV_PCT(100), 64);
    lv_obj_align(relay_card, LV_ALIGN_TOP_MID, 0, 304);
    lv_obj_set_style_bg_color(relay_card, C_BG_ELEVATED, 0);

    lv_obj_t *relay_icon = lv_label_create(relay_card);
    lv_label_set_text(relay_icon, LV_SYMBOL_POWER);
    bool relay_on = device_manager_get_relay();
    lv_obj_set_style_text_color(relay_icon,
        relay_on ? C_ACCENT_GREEN : C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(relay_icon, FONT_DISPLAY, 0);
    lv_obj_align(relay_icon, LV_ALIGN_LEFT_MID, 8, 0);

    lv_obj_t *relay_lbl = lv_label_create(relay_card);
    lv_label_set_text(relay_lbl, "Relé Principal");
    lv_obj_set_style_text_color(relay_lbl, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(relay_lbl, FONT_LABEL, 0);
    lv_obj_align_to(relay_lbl, relay_icon, LV_ALIGN_OUT_RIGHT_MID, 12, -8);

    lv_obj_t *relay_sub = lv_label_create(relay_card);
    lv_label_set_text(relay_sub, relay_on ? "Ligado" : "Desligado");
    lv_obj_set_style_text_color(relay_sub, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(relay_sub, FONT_SMALL, 0);
    lv_obj_align_to(relay_sub, relay_lbl, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 2);

    lv_obj_t *relay_sw = lv_switch_create(relay_card);
    lv_obj_set_size(relay_sw, 52, 28);
    lv_obj_align(relay_sw, LV_ALIGN_RIGHT_MID, -8, 0);
    if (relay_on) lv_obj_add_state(relay_sw, LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(relay_sw, C_BG_OVERLAY, 0);
    lv_obj_set_style_bg_color(relay_sw,
        C_ACCENT_GREEN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_add_event_cb(relay_sw, [](lv_event_t *e) {
        bool state = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
        mqtt_publish_relay(state);
    }, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_flag(relay_card, LV_OBJ_FLAG_CLICKABLE);
}

// ---- Clock timer callback ----------------------------------
static void clock_timer_cb(lv_timer_t *timer)
{
    if (!s_clock_lbl || !s_date_lbl) return;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    char time_buf[8], date_buf[20];
    strftime(time_buf, sizeof(time_buf), "%H:%M", t);
    strftime(date_buf, sizeof(date_buf), "%a, %d %b", t);

    lv_label_set_text(s_clock_lbl, time_buf);
    lv_label_set_text(s_date_lbl, date_buf);
}

// ---- Event: energy updated ---------------------------------
typedef struct {
    lv_obj_t *power_lbl;
} energy_update_args_t;

static void energy_update_async(void *arg)
{
    if (!s_power_lbl) return;
    const energy_data_t *e = device_manager_get_energy();
    char buf[32];
    snprintf(buf, sizeof(buf), "%.0f W", e->power_w);
    lv_label_set_text(s_power_lbl, buf);
}

static void on_energy_updated(event_id_t id, const void *payload, void *ctx)
{
    lv_async_call(energy_update_async, NULL);
}

static void on_mqtt_changed(event_id_t id, const void *payload, void *ctx)
{
    bool connected = (id == EVT_MQTT_CONNECTED);
    // Must update LVGL from LVGL thread
    // Store bool somewhere accessible; use a static
    static bool s_mqtt_connected = false;
    s_mqtt_connected = connected;
    lv_async_call([](void *arg) {
        if (s_mqtt_dot)
            ui_update_status_dot(s_mqtt_dot, mqtt_manager_is_connected());
    }, NULL);
}

// ---- Public ------------------------------------------------
lv_obj_t *screen_home_create(void)
{
    s_screen = lv_obj_create(NULL);
    lv_obj_add_style(s_screen, &g_style_screen, 0);

    build_status_bar(s_screen);
    build_energy_summary(s_screen);
    build_favorite_cards(s_screen);
    build_nav_bar(s_screen);

    // Start clock timer (1s)
    s_clock_timer = lv_timer_create(clock_timer_cb, 1000, NULL);
    clock_timer_cb(NULL); // immediate first update

    // Subscribe to events
    event_bus_subscribe(EVT_ENERGY_UPDATED, on_energy_updated, NULL);
    event_bus_subscribe(EVT_MQTT_CONNECTED,    on_mqtt_changed, NULL);
    event_bus_subscribe(EVT_MQTT_DISCONNECTED, on_mqtt_changed, NULL);

    return s_screen;
}

void screen_home_destroy(void)
{
    if (s_clock_timer) {
        lv_timer_del(s_clock_timer);
        s_clock_timer = NULL;
    }
    s_screen = s_clock_lbl = s_date_lbl = NULL;
    s_power_lbl = s_wifi_dot = s_mqtt_dot = NULL;
}
