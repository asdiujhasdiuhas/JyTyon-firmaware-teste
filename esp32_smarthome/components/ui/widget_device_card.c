// ============================================================
//  widget_device_card.c — Universal device card widget
// ============================================================
#include "widget_device_card.h"
#include "ui_theme.h"
#include "device_manager.h"
#include "mqtt_manager.h"
#include "event_bus.h"
#include "lvgl.h"
#include <string.h>
#include <stdio.h>

// ---- Private card context ----------------------------------
typedef struct {
    device_t   *dev;
    lv_obj_t   *card;
    lv_obj_t   *icon_btn;
    lv_obj_t   *icon_lbl;
    lv_obj_t   *name_lbl;
    lv_obj_t   *state_lbl;
    lv_obj_t   *toggle_sw;
    lv_obj_t   *bri_slider;     // lights only
    lv_obj_t   *power_lbl;      // plugs only
    lv_obj_t   *vacuum_bar;     // vacuum only
} card_ctx_t;

// ---- Card icon by device type ------------------------------
static const char *get_device_icon(device_type_t type, bool on)
{
    switch (type) {
        case DEV_TYPE_LIGHT:
            return on ? LV_SYMBOL_IMAGE : LV_SYMBOL_IMAGE; // use custom font in prod
        case DEV_TYPE_PLUG:    return LV_SYMBOL_CHARGE;
        case DEV_TYPE_TV:      return LV_SYMBOL_VIDEO;
        case DEV_TYPE_VACUUM:  return LV_SYMBOL_REFRESH;
        case DEV_TYPE_RELAY:   return LV_SYMBOL_POWER;
        default:               return LV_SYMBOL_SETTINGS;
    }
}

static lv_color_t get_device_accent(device_type_t type)
{
    switch (type) {
        case DEV_TYPE_LIGHT:   return C_ACCENT_AMBER;
        case DEV_TYPE_PLUG:    return C_ACCENT_BLUE;
        case DEV_TYPE_TV:      return lv_color_hex(0x64D2FF);
        case DEV_TYPE_VACUUM:  return C_ACCENT_PURPLE;
        case DEV_TYPE_RELAY:   return C_ACCENT_GREEN;
        default:               return C_ACCENT_BLUE;
    }
}

// ---- State label text --------------------------------------
static void build_state_text(device_t *dev, char *buf, size_t len)
{
    switch (dev->type) {
        case DEV_TYPE_LIGHT:
            snprintf(buf, len, dev->light.state ?
                     "%d%% brilho" : "Desligado",
                     dev->light.brightness);
            break;
        case DEV_TYPE_PLUG:
            if (dev->plug.state)
                snprintf(buf, len, "%dW", dev->plug.power_w);
            else
                snprintf(buf, len, "Desligado");
            break;
        case DEV_TYPE_TV:
            if (dev->tv.state)
                snprintf(buf, len, "Vol: %d", dev->tv.volume);
            else
                snprintf(buf, len, "Standby");
            break;
        case DEV_TYPE_VACUUM: {
            const char *states[] = {
                "Parado", "Limpando", "Na base",
                "Retornando", "Pausado", "Erro"
            };
            int st = (int)dev->vacuum.state;
            if (st < 0 || st > 5) st = 0;
            snprintf(buf, len, "%s • Bat: %d%%",
                     states[st], dev->vacuum.battery_pct);
            break;
        }
        case DEV_TYPE_RELAY:
            snprintf(buf, len, dev->relay ? "Ligado" : "Desligado");
            break;
        default:
            buf[0] = '\0';
            break;
    }
}

// ---- Toggle event ------------------------------------------
static void on_toggle(lv_event_t *e)
{
    card_ctx_t *ctx = (card_ctx_t *)lv_event_get_user_data(e);
    device_t   *dev = ctx->dev;
    bool new_state;

    switch (dev->type) {
        case DEV_TYPE_LIGHT:
            new_state = !dev->light.state;
            mqtt_publish_light(dev->id, new_state, dev->light.brightness);
            break;
        case DEV_TYPE_PLUG:
            new_state = !dev->plug.state;
            mqtt_publish_plug(dev->id, new_state);
            break;
        case DEV_TYPE_TV:
            new_state = !dev->tv.state;
            mqtt_publish_tv(dev->id, new_state, dev->tv.volume);
            break;
        case DEV_TYPE_RELAY:
            new_state = !dev->relay;
            mqtt_publish_relay(new_state);
            break;
        default:
            return;
    }

    // Optimistic UI update
    widget_device_card_update(ctx->card);
}

// ---- Brightness slider event -------------------------------
static void on_brightness_changed(lv_event_t *e)
{
    card_ctx_t *ctx = (card_ctx_t *)lv_event_get_user_data(e);
    lv_obj_t *slider = lv_event_get_target(e);
    uint8_t bri = (uint8_t)lv_slider_get_value(slider);
    if (ctx->dev->type == DEV_TYPE_LIGHT) {
        ctx->dev->light.brightness = bri;
        if (ctx->dev->light.state)
            mqtt_publish_light(ctx->dev->id, true, bri);
    }
}

// ---- Public: create card -----------------------------------
lv_obj_t *widget_device_card_create(lv_obj_t *parent, device_t *dev,
                                      lv_coord_t w, lv_coord_t h)
{
    card_ctx_t *ctx = (card_ctx_t *)malloc(sizeof(card_ctx_t));
    if (!ctx) return NULL;
    memset(ctx, 0, sizeof(card_ctx_t));
    ctx->dev = dev;

    lv_color_t accent = get_device_accent(dev->type);

    // ---- Outer card ----
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, w, h);
    lv_obj_add_style(card, &g_style_card, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_user_data(card, ctx);
    ctx->card = card;
    dev->ui_card = card;

    // ---- Icon circle (top-left) ----
    lv_obj_t *icon_circle = lv_obj_create(card);
    lv_obj_set_size(icon_circle, 44, 44);
    lv_obj_set_style_radius(icon_circle, 22, 0);
    lv_obj_set_style_bg_color(icon_circle, accent, 0);
    lv_obj_set_style_bg_opa(icon_circle, LV_OPA_20, 0);
    lv_obj_set_style_border_color(icon_circle, accent, 0);
    lv_obj_set_style_border_width(icon_circle, 1, 0);
    lv_obj_set_style_border_opa(icon_circle, LV_OPA_50, 0);
    lv_obj_set_style_pad_all(icon_circle, 0, 0);
    lv_obj_align(icon_circle, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *icon_lbl = lv_label_create(icon_circle);
    lv_label_set_text(icon_lbl, get_device_icon(dev->type, false));
    lv_obj_set_style_text_color(icon_lbl, accent, 0);
    lv_obj_set_style_text_font(icon_lbl, FONT_ICON, 0);
    lv_obj_center(icon_lbl);
    ctx->icon_lbl = icon_lbl;
    ctx->icon_btn = icon_circle;

    // ---- Toggle switch (top-right) ----
    lv_obj_t *sw = lv_switch_create(card);
    lv_obj_set_size(sw, 46, 24);
    lv_obj_align(sw, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(sw, C_BG_OVERLAY, 0);
    lv_obj_set_style_bg_color(sw, C_ACCENT_GREEN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(sw, on_toggle, LV_EVENT_VALUE_CHANGED, ctx);
    ctx->toggle_sw = sw;

    // ---- Device name ----
    lv_obj_t *name_lbl = lv_label_create(card);
    lv_label_set_text(name_lbl, dev->name);
    lv_obj_set_style_text_color(name_lbl, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(name_lbl, FONT_LABEL, 0);
    lv_obj_align(name_lbl, LV_ALIGN_BOTTOM_LEFT, 0, -22);
    lv_label_set_long_mode(name_lbl, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(name_lbl, w - PAD_CARD * 2);
    ctx->name_lbl = name_lbl;

    // ---- State text ----
    lv_obj_t *state_lbl = lv_label_create(card);
    lv_obj_set_style_text_color(state_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(state_lbl, FONT_SMALL, 0);
    lv_obj_align(state_lbl, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    ctx->state_lbl = state_lbl;

    // ---- Brightness slider (lights only) ----
    if (dev->type == DEV_TYPE_LIGHT) {
        lv_obj_t *sl = lv_slider_create(card);
        lv_obj_set_size(sl, w - PAD_CARD * 2, 6);
        lv_obj_align(sl, LV_ALIGN_BOTTOM_MID, 0, -40);
        lv_slider_set_range(sl, 0, 100);
        lv_slider_set_value(sl, dev->light.brightness, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(sl, C_BG_OVERLAY, LV_PART_MAIN);
        lv_obj_set_style_bg_color(sl, C_ACCENT_AMBER, LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(sl, C_ACCENT_AMBER, LV_PART_KNOB);
        lv_obj_set_style_radius(sl, 3, LV_PART_KNOB);
        lv_obj_set_style_pad_all(sl, 4, LV_PART_KNOB);
        lv_obj_add_event_cb(sl, on_brightness_changed,
                            LV_EVENT_VALUE_CHANGED, ctx);
        ctx->bri_slider = sl;
    }

    // ---- Vacuum progress bar ----
    if (dev->type == DEV_TYPE_VACUUM) {
        lv_obj_t *bar = lv_bar_create(card);
        lv_obj_set_size(bar, w - PAD_CARD * 2, 6);
        lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -40);
        lv_bar_set_range(bar, 0, 100);
        lv_bar_set_value(bar, dev->vacuum.clean_pct, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(bar, C_BG_OVERLAY, LV_PART_MAIN);
        lv_obj_set_style_bg_color(bar, C_ACCENT_PURPLE, LV_PART_INDICATOR);
        lv_obj_set_style_radius(bar, RADIUS_PILL, 0);
        ctx->vacuum_bar = bar;
    }

    // Initial state render
    widget_device_card_update(card);
    return card;
}

// ---- Public: update card from device state -----------------
void widget_device_card_update(lv_obj_t *card)
{
    card_ctx_t *ctx = (card_ctx_t *)lv_obj_get_user_data(card);
    if (!ctx || !ctx->dev) return;

    device_t *dev = ctx->dev;
    bool on = false;

    switch (dev->type) {
        case DEV_TYPE_LIGHT:   on = dev->light.state;  break;
        case DEV_TYPE_PLUG:    on = dev->plug.state;   break;
        case DEV_TYPE_TV:      on = dev->tv.state;     break;
        case DEV_TYPE_RELAY:   on = dev->relay;        break;
        case DEV_TYPE_VACUUM:  on = dev->vacuum.state == VACUUM_CLEANING; break;
        default: break;
    }

    // Switch state (avoid feedback loop — check current state)
    if (lv_obj_has_state(ctx->toggle_sw, LV_STATE_CHECKED) != on) {
        if (on) lv_obj_add_state(ctx->toggle_sw, LV_STATE_CHECKED);
        else    lv_obj_clear_state(ctx->toggle_sw, LV_STATE_CHECKED);
    }

    // Card border glow when ON
    if (on) {
        lv_color_t accent = get_device_accent(dev->type);
        lv_obj_set_style_border_color(card, accent, 0);
        lv_obj_set_style_border_opa(card, LV_OPA_80, 0);
        lv_obj_set_style_shadow_color(card, accent, 0);
        lv_obj_set_style_shadow_opa(card, LV_OPA_30, 0);
        lv_obj_set_style_shadow_width(card, 14, 0);
    } else {
        lv_obj_set_style_border_color(card, C_BORDER, 0);
        lv_obj_set_style_border_opa(card, LV_OPA_50, 0);
        lv_obj_set_style_shadow_opa(card, LV_OPA_TRANSP, 0);
    }

    // State label
    char state_buf[48];
    build_state_text(dev, state_buf, sizeof(state_buf));
    lv_label_set_text(ctx->state_lbl, state_buf);

    // Brightness slider
    if (ctx->bri_slider)
        lv_slider_set_value(ctx->bri_slider,
                            dev->light.brightness, LV_ANIM_ON);

    // Vacuum bar
    if (ctx->vacuum_bar)
        lv_bar_set_value(ctx->vacuum_bar,
                         dev->vacuum.clean_pct, LV_ANIM_ON);
}
