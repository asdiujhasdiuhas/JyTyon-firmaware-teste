#pragma once
// ============================================================
//  ui_theme.h — Dark mode design system for LVGL
// ============================================================
#include "lvgl.h"

// ---- Color Palette -----------------------------------------
// Background layers (darkest → lightest surface)
#define C_BG_BASE       lv_color_hex(0x0D1117)   // deep navy-black
#define C_BG_SURFACE    lv_color_hex(0x161B22)   // card background
#define C_BG_ELEVATED   lv_color_hex(0x21262D)   // elevated card
#define C_BG_OVERLAY    lv_color_hex(0x30363D)   // modal / pressed

// Accent colors
#define C_ACCENT_BLUE   lv_color_hex(0x58A6FF)   // primary action
#define C_ACCENT_GREEN  lv_color_hex(0x3FB950)   // ON / success
#define C_ACCENT_AMBER  lv_color_hex(0xF0B429)   // warning / warm light
#define C_ACCENT_RED    lv_color_hex(0xF85149)   // error / off-alert
#define C_ACCENT_PURPLE lv_color_hex(0xBC8CFF)   // vacuum / special

// Text
#define C_TEXT_PRIMARY  lv_color_hex(0xE6EDF3)   // main text
#define C_TEXT_SECONDARY lv_color_hex(0x8B949E)  // labels, subtext
#define C_TEXT_DISABLED lv_color_hex(0x484F58)   // inactive

// State colors
#define C_STATE_ON      C_ACCENT_GREEN
#define C_STATE_OFF     lv_color_hex(0x30363D)
#define C_STATE_STANDBY C_ACCENT_AMBER

// Border
#define C_BORDER        lv_color_hex(0x30363D)

// ---- Typography --------------------------------------------
// You need these fonts compiled into LVGL via lv_conf.h:
// LV_FONT_MONTSERRAT_12, 14, 16, 20, 24, 32, 48
#define FONT_SMALL      &lv_font_montserrat_12
#define FONT_BODY       &lv_font_montserrat_14
#define FONT_LABEL      &lv_font_montserrat_16
#define FONT_HEADING    &lv_font_montserrat_20
#define FONT_TITLE      &lv_font_montserrat_24
#define FONT_DISPLAY    &lv_font_montserrat_32
#define FONT_HERO       &lv_font_montserrat_48
#define FONT_ICON       &lv_font_montserrat_24  // for symbol icons

// ---- Spacing / radii ---------------------------------------
#define RADIUS_CARD     16
#define RADIUS_BTN      12
#define RADIUS_CHIP     8
#define RADIUS_PILL     100  // fully rounded

#define PAD_SCREEN      12
#define PAD_CARD        16
#define PAD_INNER       8
#define CARD_GAP        10

// ---- Named LVGL style objects (initialised at boot) --------
// Use theme_init() before any screen is created.

extern lv_style_t g_style_screen;
extern lv_style_t g_style_card;
extern lv_style_t g_style_card_elevated;
extern lv_style_t g_style_btn_primary;
extern lv_style_t g_style_btn_on;
extern lv_style_t g_style_btn_off;
extern lv_style_t g_style_label_primary;
extern lv_style_t g_style_label_secondary;
extern lv_style_t g_style_label_title;
extern lv_style_t g_style_slider;
extern lv_style_t g_style_bar_on;
extern lv_style_t g_style_bar_off;

void ui_theme_init(void);

// ---- Convenience builder -----------------------------------
// Create a card container with standard styling
lv_obj_t *ui_create_card(lv_obj_t *parent, lv_coord_t w, lv_coord_t h);

// Create a round icon button (pressed → highlight)
lv_obj_t *ui_create_icon_btn(lv_obj_t *parent,
                               const char *symbol,
                               lv_color_t color,
                               lv_coord_t size);

// Apply ON/OFF color to any object background
void ui_set_state_color(lv_obj_t *obj, bool on);

// Status dot (green/red indicator)
lv_obj_t *ui_create_status_dot(lv_obj_t *parent, bool connected);
void      ui_update_status_dot(lv_obj_t *dot, bool connected);
