#include "modal.h"
#include "page.h"
#include "source.h"
#include "theme.h"
#include "widgets.h"

static struct {
    lv_obj_t *zone, *time, *date, *week, *upgraded, *uptime;
} ui;

static upgrade_t upgrades[UPGRADES_MAX];

static void open_upgrades(void)
{
    static const modal_spec_t spec = {
        .title = "Upgraded this week",
        .columns = 3,
        .headers = {"Package", "From", "To"},
        .weights = {4, 3, 3},
        .empty = "Nothing upgraded this week.",
    };
    int n = source_upgrades(upgrades, UPGRADES_MAX);
    n = n < 0 ? 0 : n;
    lv_obj_t *body = modal_open(&spec, n);
    for (int i = 0; i < n; i++) {
        const char *cells[] = {upgrades[i].name, upgrades[i].from, upgrades[i].to};
        modal_add_row(body, &spec, cells);
    }
}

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
    ui.week = widget_stat(stats, "Week", NULL);
    ui.upgraded = widget_stat(stats, "Upgraded", open_upgrades);
    ui.uptime = widget_stat(stats, "Uptime", NULL);
    today_update();
}

static const page_detail_t details[] = {{"upgrades", open_upgrades}};

const page_t page_today = {
    .name = "Today",
    .icon = &ICON_TODAY,
    .build = today_build,
    .update = today_update,
    .update_ms = 1000,
    .details = details,
    .details_count = sizeof details / sizeof details[0],
};
