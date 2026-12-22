#include "modal.h"

#include "theme.h"
#include "widgets.h"

#include <stdio.h>

enum { HEADER_HEIGHT = 44, CLOSE_WIDTH = 88, ROW_PAD = 6 };

static lv_obj_t *overlay;

static void close_clicked(lv_event_t *e)
{
    (void)e;
    modal_close();
}

static void add_cells(lv_obj_t *row, const modal_spec_t *spec, const char *const cells[],
                      theme_text_t kind)
{
    for (uint8_t c = 0; c < spec->columns; c++) {
        lv_obj_t *cell = theme_text(row, kind, cells[c]);
        lv_obj_set_width(cell, 0);
        lv_obj_set_flex_grow(cell, spec->weights[c]);
        lv_obj_set_height(cell, lv_font_get_line_height(lv_obj_get_style_text_font(cell, 0)));
        lv_label_set_long_mode(cell, LV_LABEL_LONG_MODE_DOTS);
    }
}

static lv_obj_t *table_row(lv_obj_t *parent)
{
    lv_obj_t *row = widget_row(parent);
    lv_obj_set_style_pad_column(row, THEME_GAP, 0);
    lv_obj_set_style_pad_ver(row, ROW_PAD, 0);
    lv_obj_add_style(row, &theme_styles()->rule_bottom, 0);
    return row;
}

lv_obj_t *modal_open(const modal_spec_t *spec, int rows)
{
    modal_close();
    overlay = theme_box(lv_layer_top());
    lv_obj_set_size(overlay, lv_pct(100), lv_pct(100));
    lv_obj_add_style(overlay, &theme_styles()->screen, 0);
    lv_obj_set_clickable(overlay, true);
    lv_obj_set_flex_flow(overlay, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(overlay, THEME_PAD_X, 0);

    lv_obj_t *header = widget_row(overlay);
    lv_obj_set_height(header, HEADER_HEIGHT);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    char title[64];
    if (spec->hide_count) {
        snprintf(title, sizeof title, "%s", spec->title);
    } else {
        snprintf(title, sizeof title, "%s \xc2\xb7 %d", spec->title, rows);
    }
    theme_text(header, TEXT_EYEBROW, title);
    lv_obj_t *close = theme_box(header);
    lv_obj_set_size(close, CLOSE_WIDTH, HEADER_HEIGHT);
    lv_obj_set_clickable(close, true);
    lv_obj_add_style(close, &theme_styles()->pressed, LV_STATE_PRESSED);
    lv_obj_set_flex_flow(close, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(close, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *label = theme_text(close, TEXT_EYEBROW, "Close");
    lv_obj_set_style_text_color(label, theme_palette()->accent, 0);
    lv_obj_add_event_cb(close, close_clicked, LV_EVENT_CLICKED, NULL);

    lv_obj_t *heads = table_row(overlay);
    lv_obj_set_style_border_color(heads, theme_palette()->ink3, 0);
    add_cells(heads, spec, spec->headers, TEXT_EYEBROW);

    lv_obj_t *body = widget_column(overlay);
    lv_obj_set_height(body, 0);
    lv_obj_set_flex_grow(body, 1);
    lv_obj_set_scrollable(body, true);
    lv_obj_set_clickable(body, true);
    lv_obj_set_scroll_dir(body, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(body, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_add_style(body, &theme_styles()->scrollbar, LV_PART_SCROLLBAR);

    if (rows == 0) {
        lv_obj_t *empty = theme_text(body, TEXT_BODY, spec->empty);
        lv_obj_set_style_pad_top(empty, 12, 0);
    }
    return body;
}

void modal_add_row(lv_obj_t *body, const modal_spec_t *spec, const char *const cells[])
{
    add_cells(table_row(body), spec, cells, TEXT_BODY);
}

void modal_close(void)
{
    if (overlay != NULL) {
        lv_obj_delete(overlay);
        overlay = NULL;
    }
}

bool modal_is_open(void)
{
    return overlay != NULL;
}

void modal_add_note(lv_obj_t *body, const char *text)
{
    lv_obj_t *note = theme_text(body, TEXT_EYEBROW, text);
    lv_obj_set_width(note, lv_pct(100));
    lv_obj_set_style_margin_top(note, THEME_GAP, 0);
}
