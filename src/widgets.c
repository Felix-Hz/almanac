#include "widgets.h"

#include "theme.h"

#include <stdio.h>

lv_obj_t *widget_column(lv_obj_t *parent)
{
    lv_obj_t *col = theme_box(parent);
    lv_obj_set_size(col, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    return col;
}

lv_obj_t *widget_row(lv_obj_t *parent)
{
    lv_obj_t *row = theme_box(parent);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    return row;
}

void widget_spacer(lv_obj_t *parent)
{
    lv_obj_t *s = theme_box(parent);
    lv_obj_set_width(s, 1);
    lv_obj_set_flex_grow(s, 1);
}

lv_obj_t *widget_page_header(lv_obj_t *page, int number, const char *title, const char *aside)
{
    lv_obj_t *row = widget_row(page);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    char left[48];
    snprintf(left, sizeof left, "[ %02d ] %s", number, title);
    theme_text(row, TEXT_EYEBROW, left);
    return theme_text(row, TEXT_EYEBROW, aside);
}

lv_obj_t *widget_stats_row(lv_obj_t *parent)
{
    lv_obj_t *row = widget_row(parent);
    lv_obj_add_style(row, &theme_styles()->rule_top, 0);
    lv_obj_set_style_pad_top(row, 10, 0);
    lv_obj_set_style_pad_column(row, THEME_GAP, 0);
    return row;
}

lv_obj_t *widget_stat(lv_obj_t *row, const char *label, const char *value)
{
    lv_obj_t *cell = widget_column(row);
    lv_obj_set_width(cell, 0);
    lv_obj_set_flex_grow(cell, 1);
    lv_obj_set_style_pad_row(cell, 4, 0);
    theme_text(cell, TEXT_EYEBROW, label);
    return theme_text(cell, TEXT_VALUE, value);
}
