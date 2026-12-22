#include "page.h"
#include "source.h"
#include "theme.h"
#include "widgets.h"

enum { SPARK_W = 64, SPARK_H = 24 };

static struct {
    lv_obj_t *temp, *temp_note, *spark, *load, *load_note, *mem, *mem_bar, *mem_note, *power,
        *power_note;
} ui;

static system_input_t input;
static widget_series_t series = {.values = input.temp_history};

static void system_update(void)
{
    if (source_system(&input) != 0) {
        return;
    }
    series.count = input.history_count;
    system_view_t v;
    system_format(&input, &v);
    lv_label_set_text(ui.temp, v.temp);
    lv_label_set_text(ui.temp_note, v.temp_note);
    lv_obj_invalidate(ui.spark);
    lv_label_set_text(ui.load, v.load);
    lv_label_set_text(ui.load_note, v.load_note);
    lv_label_set_text(ui.mem, v.mem);
    widget_bar_set(ui.mem_bar, v.mem_percent);
    lv_label_set_text(ui.mem_note, v.mem_note);
    lv_label_set_text(ui.power, v.power);
    theme_text_alert(ui.power, TEXT_FIGURE, v.power_alert);
    lv_label_set_text(ui.power_note, v.power_note);
}

static void system_build(lv_obj_t *page)
{
    lv_obj_t *header = widget_page_header(page, 2, "System", NULL);
    widget_live_badge(header, "Live \xc2\xb7 every 5 s");

    lv_obj_t *grid = widget_grid_2x2(page);

    lv_obj_t *tile = widget_tile(grid, 0, 0, "CPU temperature");
    lv_obj_t *line = widget_row(tile);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    widget_figure(line, "\xc2\xb0" "C", &ui.temp);
    ui.spark = widget_sparkline(line, SPARK_W, SPARK_H, &series);
    ui.temp_note = widget_note(tile);

    tile = widget_tile(grid, 1, 0, "Load");
    widget_figure(tile, NULL, &ui.load);
    ui.load_note = widget_note(tile);

    tile = widget_tile(grid, 0, 1, "Memory");
    widget_figure(tile, "MB", &ui.mem);
    ui.mem_bar = widget_bar(tile);
    ui.mem_note = widget_note(tile);

    tile = widget_tile(grid, 1, 1, "Power");
    widget_figure(tile, NULL, &ui.power);
    ui.power_note = widget_note(tile);

    system_update();
}

const page_t page_system = {
    .key = "system",
    .name = "System",
    .icon = &ICON_SYSTEM,
    .build = system_build,
    .update = system_update,
    .update_ms = 5000,
};
