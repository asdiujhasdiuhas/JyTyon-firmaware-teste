// ============================================================
//  ui_main.c — Screen manager with slide animation
// ============================================================
#include "ui_main.h"
#include "ui_theme.h"
#include "screen_home.h"
#include "screen_devices.h"
#include "screen_energy.h"
#include "screen_controls.h"
#include "screen_settings.h"
#include "esp_log.h"
#include <stddef.h>

static const char *TAG = "UI_MAIN";

// ---- Screen registry ---------------------------------------
typedef struct {
    lv_obj_t *(*create)(void);
    void      (*destroy)(void);
    lv_obj_t  *instance;           // NULL if not loaded
} screen_entry_t;

static screen_entry_t s_screens[SCR_COUNT] = {
    [SCR_HOME]     = { screen_home_create,     screen_home_destroy,     NULL },
    [SCR_DEVICES]  = { screen_devices_create,  screen_devices_destroy,  NULL },
    [SCR_ENERGY]   = { screen_energy_create,   screen_energy_destroy,   NULL },
    [SCR_CONTROLS] = { screen_controls_create, screen_controls_destroy, NULL },
    [SCR_SETTINGS] = { screen_settings_create, screen_settings_destroy, NULL },
};

static ui_screen_t s_current = SCR_HOME;

// ---- Navigation --------------------------------------------
void ui_navigate_to(ui_screen_t target)
{
    if (target == s_current) return;
    if (target >= SCR_COUNT) return;

    ESP_LOGI(TAG, "Navigate %d → %d", s_current, target);

    // Lazy-create target screen
    if (!s_screens[target].instance) {
        s_screens[target].instance = s_screens[target].create();
    }

    // Slide direction: right if going forward, left if going back
    lv_scr_load_anim_t anim = (target > s_current)
        ? LV_SCR_LOAD_ANIM_MOVE_LEFT
        : LV_SCR_LOAD_ANIM_MOVE_RIGHT;

    lv_scr_load_anim(s_screens[target].instance, anim, 250, 0, false);

    // Optionally destroy previous screen to free memory
    // For 480px panels with PSRAM, keep all screens loaded.
    // Uncomment below to free immediately:
    /*
    ui_screen_t prev = s_current;
    s_current = target;
    if (s_screens[prev].destroy) {
        s_screens[prev].destroy();
        s_screens[prev].instance = NULL;
    }
    */

    s_current = target;
}

ui_screen_t ui_current_screen(void) { return s_current; }

// ---- Init --------------------------------------------------
void ui_main_init(void)
{
    ui_theme_init();

    // Create and load the home screen immediately
    s_screens[SCR_HOME].instance = s_screens[SCR_HOME].create();
    lv_disp_load_scr(s_screens[SCR_HOME].instance);

    // Pre-create other screens in background (optional, uses more RAM)
    // for (int i = 1; i < SCR_COUNT; i++) {
    //     s_screens[i].instance = s_screens[i].create();
    // }
}
