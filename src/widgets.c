#include "widgets.h"

#include "theme.h"

#include <stdio.h>

enum { ROW_HEIGHT = 36, LABEL_COLUMN = 104, CHEVRON_GAP = 6 };

#define CHEVRON "\xe2\x80\xba"

static void action_clicked(lv_event_t *e)
{
    widget_action_t action = (widget_action_t)lv_event_get_user_data(e);
    action();
}

static void make_tappable(lv_obj_t *obj, widget_action_t action)
{
    lv_obj_set_clickable(obj, true);
    lv_obj_add_style(obj, &theme_styles()->pressed, LV_STATE_PRESSED);
    lv_obj_add_event_cb(obj, action_clicked, LV_EVENT_CLICKED, (void *)action);
}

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
    lv_obj_set_size(s, 1, 1);
    lv_obj_set_flex_grow(s, 1);
}

lv_obj_t *widget_page_header(lv_obj_t *page, int number, const char *title, const char *aside)
{
    lv_obj_t *row = widget_row(page);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    char left[48];
    if (number > 0) {
        snprintf(left, sizeof left, "[ %02d ] %s", number, title);
    } else {
        snprintf(left, sizeof left, "%s", title);
    }
    theme_text(row, TEXT_EYEBROW, left);
    if (aside == NULL) {
        return row;
    }
    return theme_text(row, TEXT_EYEBROW, aside);
}

lv_obj_t *widget_live_badge(lv_obj_t *header, const char *text)
{
    lv_obj_t *badge = theme_box(header);
    lv_obj_set_size(badge, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(badge, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(badge, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(badge, 6, 0);
    lv_obj_t *dot = theme_box(badge);
    lv_obj_set_size(dot, 6, 6);
    lv_obj_set_style_bg_color(dot, theme_palette()->accent, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    return theme_text(badge, TEXT_EYEBROW, text);
}

lv_obj_t *widget_stats_row(lv_obj_t *parent)
{
    lv_obj_t *row = widget_row(parent);
    lv_obj_add_style(row, &theme_styles()->rule_top, 0);
    lv_obj_set_style_pad_top(row, 10, 0);
    lv_obj_set_style_pad_column(row, THEME_GAP, 0);
    return row;
}

lv_obj_t *widget_stat(lv_obj_t *row, const char *label, widget_action_t action)
{
    lv_obj_t *cell = widget_column(row);
    lv_obj_set_width(cell, 0);
    lv_obj_set_flex_grow(cell, 1);
    lv_obj_set_style_pad_row(cell, 4, 0);
    theme_text(cell, TEXT_EYEBROW, label);
    lv_obj_t *line = widget_row(cell);
    lv_obj_set_style_pad_column(line, CHEVRON_GAP, 0);
    lv_obj_t *value = theme_text(line, TEXT_VALUE, "");
    if (action != NULL) {
        make_tappable(cell, action);
        theme_text(line, TEXT_LINK, CHEVRON);
    }
    return value;
}

lv_obj_t *widget_grid_2x2(lv_obj_t *parent)
{
    static const int32_t cols[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    static const int32_t rows[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    lv_obj_t *grid = theme_box(parent);
    lv_obj_set_width(grid, lv_pct(100));
    lv_obj_set_flex_grow(grid, 1);
    lv_obj_set_grid_dsc_array(grid, cols, rows);
    lv_obj_set_style_pad_column(grid, THEME_PAD_X, 0);
    lv_obj_set_style_margin_top(grid, 8, 0);
    return grid;
}

lv_obj_t *widget_tile(lv_obj_t *grid, int col, int row, const char *label)
{
    lv_obj_t *tile = theme_box(grid);
    lv_obj_set_grid_cell(tile, LV_GRID_ALIGN_STRETCH, col, 1, LV_GRID_ALIGN_STRETCH, row, 1);
    lv_obj_add_style(tile, &theme_styles()->rule_top, 0);
    lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_top(tile, 9, 0);
    lv_obj_set_style_pad_row(tile, 4, 0);
    theme_text(tile, TEXT_EYEBROW, label);
    return tile;
}

lv_obj_t *widget_figure(lv_obj_t *parent, const char *unit, lv_obj_t **figure)
{
    lv_obj_t *row = widget_row(parent);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(row, 4, 0);
    *figure = theme_text(row, TEXT_FIGURE, "");
    if (unit != NULL) {
        lv_obj_t *u = theme_text(row, TEXT_VALUE, unit);
        lv_obj_set_style_text_color(u, theme_palette()->ink2, 0);
        lv_obj_set_style_pad_bottom(u, 4, 0);
    }
    return row;
}

lv_obj_t *widget_note(lv_obj_t *parent)
{
    return theme_text(parent, TEXT_BODY, "");
}

lv_obj_t *widget_bar(lv_obj_t *parent)
{
    lv_obj_t *track = theme_box(parent);
    lv_obj_set_size(track, lv_pct(100), 4);
    lv_obj_set_style_bg_color(track, theme_palette()->tint, 0);
    lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_top(track, 4, 0);
    lv_obj_t *fill = theme_box(track);
    lv_obj_set_size(fill, 0, lv_pct(100));
    lv_obj_set_style_bg_color(fill, theme_palette()->accent, 0);
    lv_obj_set_style_bg_opa(fill, LV_OPA_COVER, 0);
    return track;
}

void widget_bar_set(lv_obj_t *bar, int percent)
{
    percent = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    lv_obj_set_width(lv_obj_get_child(bar, 0), lv_pct(percent));
}

static void sparkline_draw(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_current_target_obj(e);
    const widget_series_t *s = lv_event_get_user_data(e);
    if (s->count < 2) {
        return;
    }
    enum { DOT = 6 };
    lv_area_t box;
    lv_obj_get_coords(obj, &box);
    int32_t w = lv_area_get_width(&box) - DOT, h = lv_area_get_height(&box) - DOT;

    double lo = s->values[0], hi = s->values[0];
    for (size_t i = 1; i < s->count; i++) {
        lo = s->values[i] < lo ? s->values[i] : lo;
        hi = s->values[i] > hi ? s->values[i] : hi;
    }
    double span = hi - lo < 1.0 ? 1.0 : hi - lo;

    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = theme_palette()->ink3;
    line.width = 2;
    line.round_start = line.round_end = 1;

    lv_layer_t *layer = lv_event_get_layer(e);
    lv_point_precise_t prev = {0};
    for (size_t i = 0; i < s->count; i++) {
        lv_point_precise_t p = {
            .x = box.x1 + DOT / 2 + (lv_value_precise_t)((int32_t)i * w / (int32_t)(s->count - 1)),
            .y = box.y1 + DOT / 2 + (lv_value_precise_t)(h - (int32_t)((s->values[i] - lo) / span * h)),
        };
        if (i > 0) {
            line.p1 = prev;
            line.p2 = p;
            lv_draw_line(layer, &line);
        }
        prev = p;
    }

    lv_draw_rect_dsc_t dot;
    lv_draw_rect_dsc_init(&dot);
    dot.bg_color = theme_palette()->accent;
    dot.bg_opa = LV_OPA_COVER;
    lv_area_t a = {(int32_t)prev.x - DOT / 2, (int32_t)prev.y - DOT / 2, (int32_t)prev.x + DOT / 2 - 1,
                   (int32_t)prev.y + DOT / 2 - 1};
    lv_draw_rect(layer, &dot, &a);
}

lv_obj_t *widget_sparkline(lv_obj_t *parent, int32_t w, int32_t h, const widget_series_t *s)
{
    lv_obj_t *obj = theme_box(parent);
    lv_obj_set_size(obj, w, h);
    lv_obj_add_event_cb(obj, sparkline_draw, LV_EVENT_DRAW_MAIN, (void *)s);
    return obj;
}

lv_obj_t *widget_list(lv_obj_t *parent)
{
    lv_obj_t *list = widget_column(parent);
    lv_obj_set_style_border_side(list, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(list, 1, 0);
    lv_obj_set_style_border_color(list, theme_palette()->ink3, 0);
    return list;
}

lv_obj_t *widget_list_row(lv_obj_t *list, const char *label, widget_action_t action)
{
    lv_obj_t *row = widget_row(list);
    lv_obj_set_height(row, ROW_HEIGHT);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(row, &theme_styles()->rule_bottom, 0);
    lv_obj_t *l = theme_text(row, TEXT_EYEBROW, label);
    lv_obj_set_width(l, LABEL_COLUMN);
    lv_obj_t *value = theme_text(row, TEXT_VALUE, "");
    lv_obj_set_flex_grow(value, 1);
    if (action != NULL) {
        make_tappable(row, action);
        theme_text(row, TEXT_LINK, CHEVRON);
    }
    return value;
}

// Muted text at the right of a list row, before its chevron.
lv_obj_t *widget_list_aside(lv_obj_t *value)
{
    lv_obj_t *aside = theme_text(lv_obj_get_parent(value), TEXT_EYEBROW, "");
    lv_obj_set_style_text_color(aside, theme_palette()->ink3, 0);
    lv_obj_move_to_index(aside, lv_obj_get_index(value) + 1);
    lv_obj_set_style_margin_right(aside, 8, 0);
    return aside;
}

enum { CHOICE_HEIGHT = 36 };

static void choice_clicked(lv_event_t *e)
{
    lv_obj_t *button = lv_event_get_current_target_obj(e);
    lv_obj_t *group = lv_obj_get_parent(button);
    widget_choice_t cb = (widget_choice_t)lv_event_get_user_data(e);
    cb(group, (size_t)(uintptr_t)lv_obj_get_user_data(button));
}

lv_obj_t *widget_choice(lv_obj_t *parent, const char *const *labels, size_t n, widget_choice_t cb)
{
    lv_obj_t *group = theme_box(parent);
    lv_obj_set_height(group, CHOICE_HEIGHT);
    lv_obj_set_flex_grow(group, 1);
    lv_obj_set_flex_flow(group, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(group, 6, 0);
    const theme_palette_t *p = theme_palette();
    for (size_t i = 0; i < n; i++) {
        lv_obj_t *b = theme_box(group);
        lv_obj_set_height(b, lv_pct(100));
        lv_obj_set_flex_grow(b, 1);
        lv_obj_set_clickable(b, true);
        lv_obj_set_user_data(b, (void *)(uintptr_t)i);
        lv_obj_set_style_radius(b, 4, 0);
        lv_obj_set_style_border_width(b, 1, 0);
        lv_obj_set_style_border_color(b, p->rule, 0);
        lv_obj_set_style_text_color(b, p->ink3, 0);
        lv_obj_add_style(b, &theme_styles()->pressed, LV_STATE_PRESSED);
        lv_obj_set_style_bg_color(b, p->tint, LV_STATE_CHECKED);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_STATE_CHECKED);
        lv_obj_set_style_border_color(b, p->accent, LV_STATE_CHECKED);
        lv_obj_set_style_text_color(b, p->accent, LV_STATE_CHECKED);
        lv_obj_t *label = lv_label_create(b);
        lv_label_set_text(label, labels[i]);
        lv_obj_center(label);
        lv_obj_add_event_cb(b, choice_clicked, LV_EVENT_CLICKED, (void *)cb);
    }
    return group;
}

void widget_choice_set(lv_obj_t *group, uint32_t checked)
{
    uint32_t n = lv_obj_get_child_count(group);
    for (uint32_t i = 0; i < n && i < 32; i++) {
        lv_obj_set_state(lv_obj_get_child(group, (int32_t)i), LV_STATE_CHECKED,
                         (checked & (1u << i)) != 0);
    }
}
