#pragma once
// ============================================================
//  ui_main.h — Screen manager & navigation
// ============================================================
#include "lvgl.h"
#include "app_config.h"

typedef enum {
    SCR_HOME = 0,
    SCR_DEVICES,
    SCR_ENERGY,
    SCR_CONTROLS,
    SCR_SETTINGS,
    SCR_COUNT,
} ui_screen_t;

void ui_main_init(void);
void ui_navigate_to(ui_screen_t screen);
ui_screen_t ui_current_screen(void);
