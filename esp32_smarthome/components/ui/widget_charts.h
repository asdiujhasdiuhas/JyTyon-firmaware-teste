#pragma once
#include "lvgl.h"
#include <stdint.h>

// Bar chart — daily energy (values in kWh, count <= 7)
lv_obj_t *widget_bar_chart_create(lv_obj_t *parent,
                                   lv_coord_t w, lv_coord_t h,
                                   const float *values,
                                   uint8_t count,
                                   const char **labels);
void widget_bar_chart_update(lv_obj_t *cont,
                              const float *values, uint8_t count);

// Donut chart — pcts[5] = {lights%, plugs%, tv%, ac%, other%}
lv_obj_t *widget_donut_chart_create(lv_obj_t *parent,
                                     lv_coord_t w, lv_coord_t h,
                                     const float *pcts);
void widget_donut_chart_update(lv_obj_t *cont, const float *pcts);

// Line chart — power in W, up to 24 points
lv_obj_t *widget_line_chart_create(lv_obj_t *parent,
                                    lv_coord_t w, lv_coord_t h,
                                    const float *values,
                                    uint8_t count);
void widget_line_chart_update(lv_obj_t *cont,
                               const float *values, uint8_t count);
