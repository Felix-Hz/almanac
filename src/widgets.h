#ifndef ALMANAC_WIDGETS_H
#define ALMANAC_WIDGETS_H

#include "lvgl.h"

lv_obj_t *widget_column(lv_obj_t *parent);
lv_obj_t *widget_row(lv_obj_t *parent);
void widget_spacer(lv_obj_t *parent);
lv_obj_t *widget_page_header(lv_obj_t *page, int number, const char *title, const char *aside);
lv_obj_t *widget_stats_row(lv_obj_t *parent);
lv_obj_t *widget_stat(lv_obj_t *row, const char *label, const char *value);

#endif
