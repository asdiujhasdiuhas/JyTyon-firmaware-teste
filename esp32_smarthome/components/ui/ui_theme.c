// ============================================================
//  ui_theme.c — Style initialisation
// ============================================================
#include "ui_theme.h"

lv_style_t g_style_screen;
lv_style_t g_style_card;
lv_style_t g_style_card_elevated;
lv_style_t g_style_btn_primary;
lv_style_t g_style_btn_on;
lv_style_t g_style_btn_off;
lv_style_t g_style_label_primary;
lv_style_t g_style_label_secondary;
lv_style_t g_style_label_title;
lv_style_t g_style_slider;
lv_style_t g_style_bar_on;
lv_style_t g_style_bar_off;

void ui_theme_init(void)
{
    // ---- Screen ----
    lv_style_init(&g_style_screen);
    lv_style_set_bg_color(&g_style_screen, C_BG_BASE);
    lv_style_set_bg_opa(&g_style_screen, LV_OPA_COVER);
    lv_style_set_text_color(&g_style_screen, C_TEXT_PRIMARY);
    lv_style_set_text_font(&g_style_screen, FONT_BODY);
    lv_style_set_pad_all(&g_style_screen, PAD_SCREEN);

    // ---- Card ----
    lv_style_init(&g_style_card);
    lv_style_set_bg_color(&g_style_card, C_BG_SURFACE);
    lv_style_set_bg_opa(&g_style_card, LV_OPA_COVER);
    lv_style_set_radius(&g_style_card, RADIUS_CARD);
    lv_style_set_border_color(&g_style_card, C_BORDER);
    lv_style_set_border_width(&g_style_card, 1);
    lv_style_set_border_opa(&g_style_card, LV_OPA_50);
    lv_style_set_pad_all(&g_style_card, PAD_CARD);
    lv_style_set_shadow_color(&g_style_card, lv_color_black());
    lv_style_set_shadow_opa(&g_style_card, LV_OPA_40);
    lv_style_set_shadow_width(&g_style_card, 12);
    lv_style_set_shadow_ofs_y(&g_style_card, 4);

    // ---- Elevated card ----
    lv_style_init(&g_style_card_elevated);
    lv_style_set_bg_color(&g_style_card_elevated, C_BG_ELEVATED);
    lv_style_set_bg_opa(&g_style_card_elevated, LV_OPA_COVER);
    lv_style_set_radius(&g_style_card_elevated, RADIUS_CARD);
    lv_style_set_border_color(&g_style_card_elevated, C_ACCENT_BLUE);
    lv_style_set_border_width(&g_style_card_elevated, 1);
    lv_style_set_border_opa(&g_style_card_elevated, LV_OPA_30);
    lv_style_set_pad_all(&g_style_card_elevated, PAD_CARD);
    lv_style_set_shadow_color(&g_style_card_elevated, C_ACCENT_BLUE);
    lv_style_set_shadow_opa(&g_style_card_elevated, LV_OPA_20);
    lv_style_set_shadow_width(&g_style_card_elevated, 16);

    // ---- Button: primary ----
    lv_style_init(&g_style_btn_primary);
    lv_style_set_bg_color(&g_style_btn_primary, C_ACCENT_BLUE);
    lv_style_set_bg_opa(&g_style_btn_primary, LV_OPA_COVER);
    lv_style_set_radius(&g_style_btn_primary, RADIUS_BTN);
    lv_style_set_text_color(&g_style_btn_primary, C_TEXT_PRIMARY);
    lv_style_set_text_font(&g_style_btn_primary, FONT_LABEL);
    lv_style_set_pad_hor(&g_style_btn_primary, 16);
    lv_style_set_pad_ver(&g_style_btn_primary, 8);

    // ---- Button ON (green glow) ----
    lv_style_init(&g_style_btn_on);
    lv_style_set_bg_color(&g_style_btn_on, C_ACCENT_GREEN);
    lv_style_set_bg_opa(&g_style_btn_on, LV_OPA_20);
    lv_style_set_border_color(&g_style_btn_on, C_ACCENT_GREEN);
    lv_style_set_border_width(&g_style_btn_on, 2);
    lv_style_set_shadow_color(&g_style_btn_on, C_ACCENT_GREEN);
    lv_style_set_shadow_opa(&g_style_btn_on, LV_OPA_40);
    lv_style_set_shadow_width(&g_style_btn_on, 12);
    lv_style_set_radius(&g_style_btn_on, RADIUS_BTN);

    // ---- Button OFF ----
    lv_style_init(&g_style_btn_off);
    lv_style_set_bg_color(&g_style_btn_off, C_BG_OVERLAY);
    lv_style_set_bg_opa(&g_style_btn_off, LV_OPA_COVER);
    lv_style_set_border_color(&g_style_btn_off, C_BORDER);
    lv_style_set_border_width(&g_style_btn_off, 1);
    lv_style_set_radius(&g_style_btn_off, RADIUS_BTN);

    // ---- Labels ----
    lv_style_init(&g_style_label_primary);
    lv_style_set_text_color(&g_style_label_primary, C_TEXT_PRIMARY);
    lv_style_set_text_font(&g_style_label_primary, FONT_BODY);

    lv_style_init(&g_style_label_secondary);
    lv_style_set_text_color(&g_style_label_secondary, C_TEXT_SECONDARY);
    lv_style_set_text_font(&g_style_label_secondary, FONT_SMALL);

    lv_style_init(&g_style_label_title);
    lv_style_set_text_color(&g_style_label_title, C_TEXT_PRIMARY);
    lv_style_set_text_font(&g_style_label_title, FONT_HEADING);

    // ---- Slider ----
    lv_style_init(&g_style_slider);
    lv_style_set_bg_color(&g_style_slider, C_BG_OVERLAY);
    lv_style_set_bg_opa(&g_style_slider, LV_OPA_COVER);
    lv_style_set_radius(&g_style_slider, RADIUS_PILL);
    lv_style_set_height(&g_style_slider, 8);

    // ---- Bar indicator ----
    lv_style_init(&g_style_bar_on);
    lv_style_set_bg_color(&g_style_bar_on, C_ACCENT_BLUE);
    lv_style_set_bg_opa(&g_style_bar_on, LV_OPA_COVER);
    lv_style_set_radius(&g_style_bar_on, RADIUS_PILL);

    lv_style_init(&g_style_bar_off);
    lv_style_set_bg_color(&g_style_bar_off, C_BG_OVERLAY);
    lv_style_set_bg_opa(&g_style_bar_off, LV_OPA_COVER);
    lv_style_set_radius(&g_style_bar_off, RADIUS_PILL);
}

// ---- Helpers -----------------------------------------------
lv_obj_t *ui_create_card(lv_obj_t *parent, lv_coord_t w, lv_coord_t h)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, w, h);
    lv_obj_add_style(card, &g_style_card, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

lv_obj_t *ui_create_icon_btn(lv_obj_t *parent,
                               const char *symbol,
                               lv_color_t color,
                               lv_coord_t size)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, size, size);
    lv_obj_set_style_radius(btn, size / 2, 0);
    lv_obj_set_style_bg_color(btn, color, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_20, 0);
    lv_obj_set_style_border_color(btn, color, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_shadow_color(btn, color, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_30, 0);
    lv_obj_set_style_shadow_width(btn, 8, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, symbol);
    lv_obj_set_style_text_color(lbl, color, 0);
    lv_obj_set_style_text_font(lbl, FONT_ICON, 0);
    lv_obj_center(lbl);
    return btn;
}

void ui_set_state_color(lv_obj_t *obj, bool on)
{
    if (on) {
        lv_obj_set_style_bg_color(obj, C_ACCENT_GREEN, 0);
        lv_obj_set_style_bg_opa(obj, LV_OPA_20, 0);
        lv_obj_set_style_border_color(obj, C_ACCENT_GREEN, 0);
        lv_obj_set_style_shadow_color(obj, C_ACCENT_GREEN, 0);
        lv_obj_set_style_shadow_opa(obj, LV_OPA_40, 0);
        lv_obj_set_style_shadow_width(obj, 10, 0);
    } else {
        lv_obj_set_style_bg_color(obj, C_BG_OVERLAY, 0);
        lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(obj, C_BORDER, 0);
        lv_obj_set_style_shadow_opa(obj, LV_OPA_TRANSP, 0);
    }
}

lv_obj_t *ui_create_status_dot(lv_obj_t *parent, bool connected)
{
    lv_obj_t *dot = lv_obj_create(parent);
    lv_obj_set_size(dot, 8, 8);
    lv_obj_set_style_radius(dot, 4, 0);
    lv_obj_set_style_border_width(dot, 0, 0);
    lv_obj_set_style_pad_all(dot, 0, 0);
    ui_update_status_dot(dot, connected);
    return dot;
}

void ui_update_status_dot(lv_obj_t *dot, bool connected)
{
    lv_obj_set_style_bg_color(dot,
        connected ? C_ACCENT_GREEN : C_ACCENT_RED, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_color(dot,
        connected ? C_ACCENT_GREEN : C_ACCENT_RED, 0);
    lv_obj_set_style_shadow_opa(dot, LV_OPA_60, 0);
    lv_obj_set_style_shadow_width(dot, 6, 0);
}
