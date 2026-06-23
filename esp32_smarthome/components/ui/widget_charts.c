// ============================================================
//  widget_charts.c — Bar, Donut and Line charts via LVGL
// ============================================================
#include "widget_charts.h"
#include "ui_theme.h"
#include "lvgl.h"
#include <stdio.h>
#include <math.h>

// ============================================================
//  BAR CHART — daily energy
// ============================================================
lv_obj_t *widget_bar_chart_create(lv_obj_t *parent,
                                    lv_coord_t w, lv_coord_t h,
                                    const float *values,
                                    uint8_t count,
                                    const char **labels)
{
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, w, h);
    lv_obj_add_style(cont, &g_style_card, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *chart = lv_chart_create(cont);
    lv_obj_set_size(chart, w - PAD_CARD * 2, h - PAD_CARD * 2 - 24);
    lv_obj_align(chart, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_chart_set_type(chart, LV_CHART_TYPE_BAR);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 50); // kWh max
    lv_chart_set_point_count(chart, count);
    lv_chart_set_div_line_count(chart, 4, 0);

    lv_obj_set_style_bg_color(chart, C_BG_SURFACE, 0);
    lv_obj_set_style_bg_opa(chart, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(chart, 0, 0);
    lv_obj_set_style_line_color(chart, C_BG_OVERLAY, LV_PART_MAIN);
    lv_obj_set_style_line_opa(chart, LV_OPA_50, LV_PART_MAIN);

    lv_chart_series_t *ser = lv_chart_add_series(chart, C_ACCENT_BLUE,
                                                   LV_CHART_AXIS_PRIMARY_Y);
    for (uint8_t i = 0; i < count; i++) {
        lv_chart_set_next_value(chart, ser, (lv_coord_t)(values[i] * 10));
    }

    // Style bars
    lv_obj_set_style_width(chart, 24, LV_PART_ITEMS);
    lv_obj_set_style_radius(chart, 6, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(chart, C_ACCENT_BLUE, LV_PART_ITEMS);
    lv_obj_set_style_bg_grad_color(chart, lv_color_hex(0x1A3A6B), LV_PART_ITEMS);
    lv_obj_set_style_bg_grad_dir(chart, LV_GRAD_DIR_VER, LV_PART_ITEMS);

    // Day labels
    if (labels) {
        lv_chart_set_axis_tick(chart, LV_CHART_AXIS_PRIMARY_X,
                               10, 5, count, 1, true, 40);
    }

    // Title label
    lv_obj_t *title = lv_label_create(cont);
    lv_label_set_text(title, "Consumo Semanal (kWh)");
    lv_obj_set_style_text_color(title, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(title, FONT_SMALL, 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 0);

    return cont;
}

// ---- Update bar chart data ---------------------------------
void widget_bar_chart_update(lv_obj_t *cont,
                               const float *values, uint8_t count)
{
    // Find the chart child (second child, after title label)
    lv_obj_t *chart = lv_obj_get_child(cont, 1);
    if (!chart) return;

    lv_chart_series_t *ser = lv_chart_get_series_next(chart, NULL);
    if (!ser) return;

    lv_chart_set_all_value(chart, ser, 0);
    for (uint8_t i = 0; i < count && i < 7; i++) {
        lv_chart_set_value_by_id(chart, ser, i,
                                  (lv_coord_t)(values[i] * 10));
    }
    lv_chart_refresh(chart);
}

// ============================================================
//  DONUT CHART — device consumption distribution
// ============================================================
// Drawn using arcs — LVGL doesn't have a native pie chart,
// so we composite multiple lv_arc objects.
typedef struct {
    lv_obj_t *arcs[5];
    lv_obj_t *legend[5];
} donut_ctx_t;

static const lv_color_t DONUT_COLORS[] = {
    // lights, plugs, tv, ac, other
    {.full = 0xF0B429},  // amber
    {.full = 0x58A6FF},  // blue
    {.full = 0x64D2FF},  // cyan
    {.full = 0x3FB950},  // green
    {.full = 0x8B949E},  // gray
};

static const char *DONUT_LABELS[] = {
    "Luzes", "Tomadas", "TV", "Ar Cond.", "Outros"
};

lv_obj_t *widget_donut_chart_create(lv_obj_t *parent,
                                      lv_coord_t w, lv_coord_t h,
                                      const float *pcts)
{
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, w, h);
    lv_obj_add_style(cont, &g_style_card, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

    // Title
    lv_obj_t *title = lv_label_create(cont);
    lv_label_set_text(title, "Distribuição de Consumo");
    lv_obj_set_style_text_color(title, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(title, FONT_SMALL, 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_coord_t arc_size = (h < w ? h : w) - PAD_CARD * 2 - 24;
    int cx = arc_size / 2 + PAD_CARD;
    int cy = arc_size / 2 + PAD_CARD + 24;

    donut_ctx_t *ctx = (donut_ctx_t *)lv_obj_get_user_data(cont);
    if (!ctx) {
        ctx = (donut_ctx_t *)malloc(sizeof(donut_ctx_t));
        memset(ctx, 0, sizeof(donut_ctx_t));
        lv_obj_set_user_data(cont, ctx);
    }

    // Draw arcs from 0 degrees, stacking each segment
    int16_t start_angle = 270; // start at top
    for (int i = 0; i < 5; i++) {
        int16_t span = (int16_t)(pcts[i] * 3.6f); // % → degrees
        if (span <= 0) { ctx->arcs[i] = NULL; continue; }

        lv_obj_t *arc = lv_arc_create(cont);
        lv_obj_set_size(arc, arc_size, arc_size);
        lv_obj_set_pos(arc, PAD_CARD, PAD_CARD + 24);
        lv_arc_set_bg_angles(arc, 0, 0);
        lv_arc_set_angles(arc, (uint16_t)start_angle,
                          (uint16_t)((start_angle + span) % 360));
        lv_arc_set_mode(arc, LV_ARC_MODE_NORMAL);
        lv_obj_set_style_arc_color(arc, DONUT_COLORS[i], LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(arc, 24, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(arc, C_BG_OVERLAY, LV_PART_MAIN);
        lv_obj_set_style_arc_width(arc, 1, LV_PART_MAIN);
        lv_obj_set_style_arc_opa(arc, LV_OPA_20, LV_PART_MAIN);
        lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
        lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
        ctx->arcs[i] = arc;

        start_angle = (int16_t)((start_angle + span) % 360);
    }

    // Centre label (total / current power)
    lv_obj_t *centre_lbl = lv_label_create(cont);
    lv_label_set_text(centre_lbl, "kWh");
    lv_obj_set_style_text_color(centre_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(centre_lbl, FONT_SMALL, 0);
    lv_obj_set_pos(centre_lbl, cx - 16, cy - 8);

    // Legend (right side)
    int leg_x = arc_size + PAD_CARD * 2;
    int leg_y = PAD_CARD + 24;
    for (int i = 0; i < 5; i++) {
        // Color dot
        lv_obj_t *dot = lv_obj_create(cont);
        lv_obj_set_size(dot, 8, 8);
        lv_obj_set_pos(dot, leg_x, leg_y + i * 22 + 2);
        lv_obj_set_style_radius(dot, 4, 0);
        lv_obj_set_style_bg_color(dot, DONUT_COLORS[i], 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(dot, 0, 0);
        lv_obj_set_style_pad_all(dot, 0, 0);

        // Label
        lv_obj_t *lbl = lv_label_create(cont);
        char buf[32];
        snprintf(buf, sizeof(buf), "%s\n%.0f%%",
                 DONUT_LABELS[i], pcts[i]);
        lv_label_set_text(lbl, buf);
        lv_obj_set_style_text_color(lbl, C_TEXT_SECONDARY, 0);
        lv_obj_set_style_text_font(lbl, FONT_SMALL, 0);
        lv_obj_set_pos(lbl, leg_x + 14, leg_y + i * 22);
        ctx->legend[i] = lbl;
    }

    return cont;
}

void widget_donut_chart_update(lv_obj_t *cont, const float *pcts)
{
    donut_ctx_t *ctx = (donut_ctx_t *)lv_obj_get_user_data(cont);
    if (!ctx) return;

    int16_t start = 270;
    for (int i = 0; i < 5; i++) {
        int16_t span = (int16_t)(pcts[i] * 3.6f);
        if (ctx->arcs[i]) {
            lv_arc_set_angles(ctx->arcs[i], (uint16_t)start,
                              (uint16_t)((start + span) % 360));
        }
        if (ctx->legend[i]) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%s\n%.0f%%",
                     DONUT_LABELS[i], pcts[i]);
            lv_label_set_text(ctx->legend[i], buf);
        }
        start = (int16_t)((start + span) % 360);
    }
}

// ============================================================
//  LINE CHART — hourly consumption
// ============================================================
lv_obj_t *widget_line_chart_create(lv_obj_t *parent,
                                     lv_coord_t w, lv_coord_t h,
                                     const float *values,
                                     uint8_t count)
{
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, w, h);
    lv_obj_add_style(cont, &g_style_card, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(cont);
    lv_label_set_text(title, "Consumo (W) — Hoje");
    lv_obj_set_style_text_color(title, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(title, FONT_SMALL, 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *chart = lv_chart_create(cont);
    lv_obj_set_size(chart, w - PAD_CARD * 2, h - PAD_CARD * 2 - 24);
    lv_obj_align(chart, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 3000);
    lv_chart_set_point_count(chart, count);

    lv_obj_set_style_bg_opa(chart, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(chart, 0, 0);
    lv_obj_set_style_line_color(chart, C_BG_OVERLAY, LV_PART_MAIN);
    lv_obj_set_style_line_opa(chart, LV_OPA_50, LV_PART_MAIN);

    lv_chart_series_t *ser = lv_chart_add_series(chart, C_ACCENT_BLUE,
                                                   LV_CHART_AXIS_PRIMARY_Y);
    lv_obj_set_style_size(chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(chart, 3, LV_PART_ITEMS);
    lv_obj_set_style_line_rounded(chart, true, LV_PART_ITEMS);

    for (uint8_t i = 0; i < count; i++)
        lv_chart_set_next_value(chart, ser, (lv_coord_t)values[i]);

    return cont;
}

void widget_line_chart_update(lv_obj_t *cont,
                                const float *values, uint8_t count)
{
    lv_obj_t *chart = lv_obj_get_child(cont, 1);
    if (!chart) return;
    lv_chart_series_t *ser = lv_chart_get_series_next(chart, NULL);
    if (!ser) return;
    lv_chart_set_all_value(chart, ser, 0);
    for (uint8_t i = 0; i < count; i++)
        lv_chart_set_value_by_id(chart, ser, i, (lv_coord_t)values[i]);
    lv_chart_refresh(chart);
}
