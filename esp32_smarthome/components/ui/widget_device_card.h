#pragma once
#include "lvgl.h"
#include "device_types.h"

lv_obj_t *widget_device_card_create(lv_obj_t *parent, device_t *dev,
                                     lv_coord_t w, lv_coord_t h);
void       widget_device_card_update(lv_obj_t *card);
