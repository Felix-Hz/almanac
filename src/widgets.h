#ifndef ALMANAC_WIDGETS_H
#define ALMANAC_WIDGETS_H

#include "lvgl.h"

#include <stddef.h>
#include <stdint.h>

typedef void (*widget_action_t)(void);

typedef struct {
    const double *values;
    size_t count;
} widget_series_t;

lv_obj_t *widget_column(lv_obj_t *parent);
lv_obj_t *widget_row(lv_obj_t *parent);
void widget_spacer(lv_obj_t *parent);
lv_obj_t *widget_page_header(lv_obj_t *page, int number, const char *title, const char *aside);
lv_obj_t *widget_live_badge(lv_obj_t *header, const char *text);

lv_obj_t *widget_stats_row(lv_obj_t *parent);
lv_obj_t *widget_stat(lv_obj_t *row, const char *label, widget_action_t action);

lv_obj_t *widget_grid_2x2(lv_obj_t *parent);
lv_obj_t *widget_tile(lv_obj_t *grid, int col, int row, const char *label);
lv_obj_t *widget_figure(lv_obj_t *parent, const char *unit, lv_obj_t **figure);
lv_obj_t *widget_note(lv_obj_t *parent);

lv_obj_t *widget_bar(lv_obj_t *parent);
void widget_bar_set(lv_obj_t *bar, int percent);

lv_obj_t *widget_sparkline(lv_obj_t *parent, int32_t w, int32_t h, const widget_series_t *s);

lv_obj_t *widget_list(lv_obj_t *parent);
lv_obj_t *widget_list_row(lv_obj_t *list, const char *label, widget_action_t action);
lv_obj_t *widget_list_aside(lv_obj_t *value);

typedef void (*widget_choice_t)(lv_obj_t *group, size_t index);
lv_obj_t *widget_choice(lv_obj_t *parent, const char *const *labels, size_t n, widget_choice_t cb);
void widget_choice_set(lv_obj_t *group, uint32_t checked);

#endif
