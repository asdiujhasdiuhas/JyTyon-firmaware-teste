// ============================================================
//  screen_devices.c — Dynamic device grid
// ============================================================
#include "screen_devices.h"
#include "ui_theme.h"
#include "widget_device_card.h"
#include "device_manager.h"
#include "event_bus.h"
#include "lvgl.h"
#include <string.h>

static lv_obj_t *s_screen = NULL;

// ---- Tab filter buttons ------------------------------------
typedef struct {
    const char     *label;
    device_type_t   type;
    lv_obj_t       *btn;
    lv_obj_t       *grid;
} filter_tab_t;

static filter_tab_t s_tabs[6];
static int          s_active_tab = 0;

static void build_type_section(lv_obj_t *parent,
                                 device_type_t type,
                                 const char *title)
{
    uint8_t count = device_manager_count_by_type(type);
    if (count == 0) return;

    lv_obj_t *sec_title = lv_label_create(parent);
    lv_label_set_text(sec_title, title);
    lv_obj_set_style_text_color(sec_title, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(sec_title, FONT_LABEL, 0);
    lv_obj_set_width(sec_title, LV_PCT(100));

    // Grid container
    lv_obj_t *grid = lv_obj_create(parent);
    lv_obj_set_width(grid, LV_PCT(100));
    lv_obj_set_height(grid, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(grid, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(grid, 0, 0);
    lv_obj_set_style_pad_all(grid, 0, 0);
    lv_obj_set_style_pad_column(grid, CARD_GAP, 0);
    lv_obj_set_style_pad_row(grid, CARD_GAP, 0);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_START,
                           LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    // Card size: 2 columns on 480px display with padding
    lv_coord_t card_w = (480 - PAD_SCREEN * 2 - CARD_GAP) / 2;
    lv_coord_t card_h = (type == DEV_TYPE_VACUUM) ? 150 : 120;

    uint8_t idx = 0;
    device_t *dev;
    while ((dev = device_manager_iter_type(type, &idx)) != NULL) {
        widget_device_card_create(grid, dev, card_w, card_h);
    }
}

// ---- Device state update event (update affected card) ------
static void on_device_state_changed(event_id_t id,
                                     const void *payload, void *ctx)
{
    if (!payload) return;
    const evt_device_state_t *evt = (const evt_device_state_t *)payload;
    device_t *dev = device_manager_find(evt->device_id);
    if (!dev || !dev->ui_card) return;

    // Schedule LVGL update from event bus thread
    lv_async_call([](void *arg) {
        device_t *d = (device_t *)arg;
        if (d && d->ui_card)
            widget_device_card_update((lv_obj_t *)d->ui_card);
    }, dev);
}

// ---- Public ------------------------------------------------
lv_obj_t *screen_devices_create(void)
{
    s_screen = lv_obj_create(NULL);
    lv_obj_add_style(s_screen, &g_style_screen, 0);
    lv_obj_set_scroll_dir(s_screen, LV_DIR_VER);
    lv_obj_set_style_pad_row(s_screen, CARD_GAP, 0);
    lv_obj_set_flex_flow(s_screen, LV_FLEX_FLOW_COLUMN);

    // Screen title
    lv_obj_t *title = lv_label_create(s_screen);
    lv_label_set_text(title, "Dispositivos");
    lv_obj_set_style_text_color(title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(title, FONT_TITLE, 0);

    // Device count chip
    lv_obj_t *count_chip = lv_obj_create(s_screen);
    lv_obj_set_size(count_chip, LV_SIZE_CONTENT, 24);
    lv_obj_set_style_bg_color(count_chip, C_ACCENT_BLUE, 0);
    lv_obj_set_style_bg_opa(count_chip, LV_OPA_20, 0);
    lv_obj_set_style_border_color(count_chip, C_ACCENT_BLUE, 0);
    lv_obj_set_style_border_width(count_chip, 1, 0);
    lv_obj_set_style_radius(count_chip, RADIUS_PILL, 0);
    lv_obj_set_style_pad_hor(count_chip, 8, 0);
    lv_obj_set_style_pad_ver(count_chip, 4, 0);
    lv_obj_clear_flag(count_chip, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *chip_lbl = lv_label_create(count_chip);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d dispositivos", device_manager_count());
    lv_label_set_text(chip_lbl, buf);
    lv_obj_set_style_text_color(chip_lbl, C_ACCENT_BLUE, 0);
    lv_obj_set_style_text_font(chip_lbl, FONT_SMALL, 0);
    lv_obj_center(chip_lbl);

    // Build one section per device type
    build_type_section(s_screen, DEV_TYPE_RELAY,  "Relé Principal");
    build_type_section(s_screen, DEV_TYPE_LIGHT,  LV_SYMBOL_IMAGE " Luzes");
    build_type_section(s_screen, DEV_TYPE_PLUG,   LV_SYMBOL_CHARGE " Tomadas");
    build_type_section(s_screen, DEV_TYPE_TV,     LV_SYMBOL_VIDEO " Televisões");
    build_type_section(s_screen, DEV_TYPE_VACUUM, LV_SYMBOL_REFRESH " Aspiradores");

    event_bus_subscribe(EVT_DEVICE_STATE_CHANGED,
                        on_device_state_changed, NULL);

    return s_screen;
}

void screen_devices_destroy(void)
{
    s_screen = NULL;
}
