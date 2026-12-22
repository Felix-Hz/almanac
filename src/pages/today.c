#include "page.h"
#include "source.h"
#include "theme.h"
#include "widgets.h"

static struct {
    lv_obj_t *zone, *time, *date, *week, *upgraded, *uptime;
} ui;

static void today_update(void)
{
    today_input_t in;
    if (source_today(&in) != 0) {
        return;
    }
    today_view_t v;
    today_format(&in, &v);
    theme_text_set(ui.zone, TEXT_EYEBROW, v.zone);
    lv_label_set_text(ui.time, v.time);
    lv_label_set_text(ui.date, v.date);
    lv_label_set_text(ui.week, v.week);
    lv_label_set_text(ui.upgraded, v.upgraded);
    lv_label_set_text(ui.uptime, v.uptime);
}

static void today_build(lv_obj_t *page)
{
    ui.zone = widget_page_header(page, 1, "Today", "");
    ui.time = theme_text(page, TEXT_DISPLAY, "");
    lv_obj_set_style_margin_top(ui.time, 10, 0);
    ui.date = theme_text(page, TEXT_TITLE, "");
    lv_obj_set_style_margin_top(ui.date, 4, 0);
    widget_spacer(page);
    lv_obj_t *stats = widget_stats_row(page);
    ui.week = widget_stat(stats, "Week", "");
    ui.upgraded = widget_stat(stats, "Upgraded", "");
    ui.uptime = widget_stat(stats, "Uptime", "");
    today_update();
}

const page_t page_today = {
    .name = "Today",
    .icon = &ICON_TODAY,
    .build = today_build,
    .update = today_update,
    .update_ms = 1000,
};
