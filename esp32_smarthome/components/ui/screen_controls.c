// ============================================================
//  screen_controls.c — Direct load control panel
// ============================================================
#include "screen_controls.h"
#include "ui_theme.h"
#include "device_manager.h"
#include "mqtt_manager.h"
#include "event_bus.h"
#include "lvgl.h"
#include <stdio.h>

static lv_obj_t *s_screen       = NULL;
static lv_obj_t *s_relay_btn    = NULL;
static lv_obj_t *s_relay_lbl    = NULL;

// ============================================================
//  BIG RELAY BUTTON
// ============================================================
static void relay_btn_cb(lv_event_t *e)
{
    bool new_state = !device_manager_get_relay();
    mqtt_publish_relay(new_state);
    // optimistic
    lv_label_set_text(s_relay_lbl, new_state ? "LIGADO" : "DESLIGADO");
    lv_obj_set_style_bg_color(s_relay_btn,
        new_state ? C_ACCENT_GREEN : C_BG_OVERLAY, 0);
    lv_obj_set_style_bg_opa(s_relay_btn,
        new_state ? LV_OPA_30 : LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_color(s_relay_btn,
        new_state ? C_ACCENT_GREEN : lv_color_black(), 0);
    lv_obj_set_style_shadow_opa(s_relay_btn,
        new_state ? LV_OPA_50 : LV_OPA_20, 0);
}

static lv_obj_t *build_relay_section(lv_obj_t *parent)
{
    lv_obj_t *card = ui_create_card(parent, LV_PCT(100), 120);
    lv_obj_set_style_bg_color(card, C_BG_ELEVATED, 0);

    // Huge power button
    lv_obj_t *btn = lv_btn_create(card);
    lv_obj_set_size(btn, 80, 80);
    lv_obj_align(btn, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_set_style_radius(btn, 40, 0);
    bool relay_on = device_manager_get_relay();
    lv_obj_set_style_bg_color(btn,
        relay_on ? C_ACCENT_GREEN : C_BG_OVERLAY, 0);
    lv_obj_set_style_bg_opa(btn,
        relay_on ? LV_OPA_30 : LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, C_ACCENT_GREEN, 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_shadow_color(btn, C_ACCENT_GREEN, 0);
    lv_obj_set_style_shadow_opa(btn,
        relay_on ? LV_OPA_50 : LV_OPA_10, 0);
    lv_obj_set_style_shadow_width(btn, 20, 0);
    lv_obj_add_event_cb(btn, relay_btn_cb, LV_EVENT_CLICKED, NULL);
    s_relay_btn = btn;

    lv_obj_t *icon = lv_label_create(btn);
    lv_label_set_text(icon, LV_SYMBOL_POWER);
    lv_obj_set_style_text_color(icon, C_ACCENT_GREEN, 0);
    lv_obj_set_style_text_font(icon, FONT_DISPLAY, 0);
    lv_obj_center(icon);

    // Labels
    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, "Relé Principal");
    lv_obj_set_style_text_color(title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(title, FONT_HEADING, 0);
    lv_obj_align_to(title, btn, LV_ALIGN_OUT_RIGHT_MID, 16, -14);

    s_relay_lbl = lv_label_create(card);
    lv_label_set_text(s_relay_lbl, relay_on ? "LIGADO" : "DESLIGADO");
    lv_obj_set_style_text_color(s_relay_lbl,
        relay_on ? C_ACCENT_GREEN : C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(s_relay_lbl, FONT_LABEL, 0);
    lv_obj_align_to(s_relay_lbl, title, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 6);

    lv_obj_t *hint = lv_label_create(card);
    lv_label_set_text(hint, "Toque para ligar / desligar");
    lv_obj_set_style_text_color(hint, C_TEXT_DISABLED, 0);
    lv_obj_set_style_text_font(hint, FONT_SMALL, 0);
    lv_obj_align_to(hint, s_relay_lbl, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 4);

    return card;
}

// ============================================================
//  VACUUM CONTROL WIDGET
// ============================================================
static void vacuum_cmd_cb(lv_event_t *e)
{
    const char *cmd = (const char *)lv_event_get_user_data(e);
    // Find first vacuum
    uint8_t idx = 0;
    device_t *dev = device_manager_iter_type(DEV_TYPE_VACUUM, &idx);
    if (!dev) return;
    mqtt_publish_vacuum_cmd(dev->id, cmd);
}

static lv_obj_t *build_vacuum_section(lv_obj_t *parent)
{
    uint8_t cnt = device_manager_count_by_type(DEV_TYPE_VACUUM);
    if (cnt == 0) return NULL;

    uint8_t idx = 0;
    device_t *dev = device_manager_iter_type(DEV_TYPE_VACUUM, &idx);
    if (!dev) return NULL;

    lv_obj_t *card = ui_create_card(parent, LV_PCT(100), 140);
    lv_obj_set_style_bg_color(card, C_BG_ELEVATED, 0);

    lv_obj_t *icon = lv_label_create(card);
    lv_label_set_text(icon, LV_SYMBOL_REFRESH);
    lv_obj_set_style_text_color(icon, C_ACCENT_PURPLE, 0);
    lv_obj_set_style_text_font(icon, FONT_DISPLAY, 0);
    lv_obj_align(icon, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, dev->name);
    lv_obj_set_style_text_color(title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(title, FONT_HEADING, 0);
    lv_obj_align_to(title, icon, LV_ALIGN_OUT_RIGHT_MID, 12, -8);

    // Status chip
    const char *state_strs[] = {
        "Parado","Limpando","Na base","Retornando","Pausado","Erro"
    };
    int st = (int)dev->vacuum.state;
    if (st < 0 || st > 5) st = 0;

    lv_obj_t *chip = lv_label_create(card);
    char chip_buf[32];
    snprintf(chip_buf, sizeof(chip_buf), "%s  Bat: %d%%",
             state_strs[st], dev->vacuum.battery_pct);
    lv_label_set_text(chip, chip_buf);
    lv_obj_set_style_text_color(chip, C_ACCENT_PURPLE, 0);
    lv_obj_set_style_text_font(chip, FONT_SMALL, 0);
    lv_obj_align_to(chip, title, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 4);

    // Progress bar
    lv_obj_t *bar = lv_bar_create(card);
    lv_obj_set_size(bar, LV_PCT(100), 8);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -36);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, dev->vacuum.clean_pct, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, C_BG_OVERLAY, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, C_ACCENT_PURPLE, LV_PART_INDICATOR);
    lv_obj_set_style_radius(bar, RADIUS_PILL, 0);

    lv_obj_t *bar_lbl = lv_label_create(card);
    char bar_buf[24];
    snprintf(bar_buf, sizeof(bar_buf), "Área: %d%%", dev->vacuum.clean_pct);
    lv_label_set_text(bar_lbl, bar_buf);
    lv_obj_set_style_text_color(bar_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(bar_lbl, FONT_SMALL, 0);
    lv_obj_align_to(bar_lbl, bar, LV_ALIGN_OUT_TOP_LEFT, 0, -2);

    // Command buttons row
    lv_obj_t *btn_row = lv_obj_create(card);
    lv_obj_set_size(btn_row, LV_PCT(100), 36);
    lv_obj_align(btn_row, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_opa(btn_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_row, 0, 0);
    lv_obj_set_style_pad_all(btn_row, 0, 0);
    lv_obj_set_style_pad_column(btn_row, 8, 0);
    lv_obj_set_flex_flow(btn_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_row, LV_FLEX_ALIGN_START,
                           LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    struct { const char *icon; const char *label; const char *cmd; } cmds[] = {
        { LV_SYMBOL_PLAY,   "Iniciar", "start" },
        { LV_SYMBOL_PAUSE,  "Pausar",  "pause" },
        { LV_SYMBOL_STOP,   "Parar",   "stop"  },
        { LV_SYMBOL_HOME,   "Base",    "dock"  },
    };
    for (int i = 0; i < 4; i++) {
        lv_obj_t *btn = lv_btn_create(btn_row);
        lv_obj_set_size(btn, LV_SIZE_CONTENT, 32);
        lv_obj_set_style_bg_color(btn, C_ACCENT_PURPLE, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_20, 0);
        lv_obj_set_style_border_color(btn, C_ACCENT_PURPLE, 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_radius(btn, RADIUS_BTN, 0);
        lv_obj_set_style_pad_hor(btn, 10, 0);
        lv_obj_add_event_cb(btn, vacuum_cmd_cb, LV_EVENT_CLICKED,
                            (void *)cmds[i].cmd);

        lv_obj_t *lbl = lv_label_create(btn);
        char lblbuf[24];
        snprintf(lblbuf, sizeof(lblbuf), "%s %s",
                 cmds[i].icon, cmds[i].label);
        lv_label_set_text(lbl, lblbuf);
        lv_obj_set_style_text_color(lbl, C_ACCENT_PURPLE, 0);
        lv_obj_set_style_text_font(lbl, FONT_SMALL, 0);
        lv_obj_center(lbl);
    }

    return card;
}

// ---- Public ------------------------------------------------
lv_obj_t *screen_controls_create(void)
{
    s_screen = lv_obj_create(NULL);
    lv_obj_add_style(s_screen, &g_style_screen, 0);
    lv_obj_set_scroll_dir(s_screen, LV_DIR_VER);
    lv_obj_set_style_pad_row(s_screen, CARD_GAP, 0);
    lv_obj_set_flex_flow(s_screen, LV_FLEX_FLOW_COLUMN);

    // Title
    lv_obj_t *title = lv_label_create(s_screen);
    lv_label_set_text(title, "Controle de Cargas");
    lv_obj_set_style_text_color(title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(title, FONT_TITLE, 0);

    // Relay
    build_relay_section(s_screen);

    // Vacuum
    build_vacuum_section(s_screen);

    // Individual lights row
    lv_obj_t *lights_title = lv_label_create(s_screen);
    lv_label_set_text(lights_title, LV_SYMBOL_IMAGE " Luzes Individuais");
    lv_obj_set_style_text_color(lights_title, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(lights_title, FONT_LABEL, 0);

    uint8_t idx = 0;
    device_t *dev;
    while ((dev = device_manager_iter_type(DEV_TYPE_LIGHT, &idx)) != NULL) {
        lv_obj_t *row_card = ui_create_card(s_screen, LV_PCT(100), 56);
        lv_obj_set_style_bg_color(row_card, C_BG_ELEVATED, 0);

        lv_obj_t *name = lv_label_create(row_card);
        lv_label_set_text(name, dev->name);
        lv_obj_set_style_text_color(name, C_TEXT_PRIMARY, 0);
        lv_obj_set_style_text_font(name, FONT_BODY, 0);
        lv_obj_align(name, LV_ALIGN_LEFT_MID, 0, 0);

        lv_obj_t *sw = lv_switch_create(row_card);
        lv_obj_set_size(sw, 46, 24);
        lv_obj_align(sw, LV_ALIGN_RIGHT_MID, 0, 0);
        if (dev->light.state)
            lv_obj_add_state(sw, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(sw, C_BG_OVERLAY, 0);
        lv_obj_set_style_bg_color(sw,
            C_ACCENT_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
        lv_obj_set_user_data(sw, dev);
        lv_obj_add_event_cb(sw, [](lv_event_t *e) {
            device_t *d = (device_t *)lv_obj_get_user_data(lv_event_get_target(e));
            bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
            if (d) mqtt_publish_light(d->id, on, d->light.brightness);
        }, LV_EVENT_VALUE_CHANGED, NULL);
    }

    return s_screen;
}

void screen_controls_destroy(void)
{
    s_screen = s_relay_btn = s_relay_lbl = NULL;
}
