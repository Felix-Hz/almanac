#include "modal.h"
#include "page.h"
#include "source.h"
#include "theme.h"
#include "widgets.h"

#include <stdio.h>

enum { WEATHER_REFRESH_MS = 60000, WEATHER_WIDTH = 132 };

static struct {
    lv_obj_t *zone, *time, *date, *week, *upgraded, *uptime;
    lv_obj_t *wx_box, *wx_icon, *wx_temp, *wx_word, *wx_range;
    uint32_t wx_at;
    bool wx_shown;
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

static const icon_t *weather_icon(weather_kind_t kind)
{
    static const icon_t *const icons[] = {
        [WX_CLEAR] = &ICON_WX_CLEAR, [WX_PARTLY] = &ICON_WX_PARTLY, [WX_CLOUD] = &ICON_WX_CLOUD,
        [WX_FOG] = &ICON_WX_FOG,     [WX_RAIN] = &ICON_WX_RAIN,     [WX_SNOW] = &ICON_WX_SNOW,
        [WX_STORM] = &ICON_WX_STORM, [WX_UNKNOWN] = &ICON_WX_CLOUD,
    };
    return icons[kind];
}

static void open_forecast(void);

static void open_forecast_clicked(lv_event_t *e)
{
    (void)e;
    open_forecast();
}

static void open_forecast(void)
{
    static const modal_spec_t spec = {
        .title = "Auckland forecast",
        .columns = 4,
        .headers = {"Day", "Sky", "High / low", "Rain"},
        .weights = {3, 4, 3, 2},
        .empty = "No forecast yet. It updates every 30 minutes.",
    };
    weather_t w;
    int n = source_weather(&w) == 0 ? (int)w.day_count : 0;
    lv_obj_t *body = modal_open(&spec, n);
    for (int i = 0; i < n; i++) {
        weather_row_t r;
        weather_format_day(&w.days[i], i == 0, &r);
        char range[32];
        snprintf(range, sizeof range, "%s / %s", r.high, r.low);
        const char *cells[] = {r.day, r.word, range, r.rain};
        modal_add_row(body, &spec, cells);
    }
    modal_add_note(body, "Weather data by Open-Meteo.com, CC BY 4.0");
}

static void weather_update(void)
{
    weather_t w;
    weather_view_t v;
    weather_format(source_weather(&w) == 0 ? &w : NULL, &v);
    lv_obj_delete(ui.wx_icon);
    ui.wx_icon = icon_create_scaled(lv_obj_get_child(ui.wx_box, 0), weather_icon(v.kind), 2);
    lv_obj_move_to_index(ui.wx_icon, 0);
    lv_label_set_text(ui.wx_temp, v.temp);
    lv_label_set_text(ui.wx_word, v.word);
    lv_label_set_text(ui.wx_range, v.range);
    ui.wx_at = lv_tick_get();
    ui.wx_shown = true;
}

static lv_obj_t *build_weather(lv_obj_t *parent)
{
    lv_obj_t *box = widget_column(parent);
    lv_obj_set_width(box, WEATHER_WIDTH);
    lv_obj_set_style_pad_row(box, 4, 0);
    lv_obj_set_style_pad_all(box, 6, 0);
    lv_obj_set_style_margin_top(box, 14, 0);
    lv_obj_set_style_radius(box, 6, 0);
    lv_obj_set_clickable(box, true);
    lv_obj_add_style(box, &theme_styles()->pressed, LV_STATE_PRESSED);
    lv_obj_add_event_cb(box, open_forecast_clicked, LV_EVENT_CLICKED, NULL);

    lv_obj_t *top = widget_row(box);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(top, 10, 0);
    lv_obj_set_style_text_color(top, theme_palette()->accent, 0);
    ui.wx_icon = icon_create_scaled(top, &ICON_WX_CLOUD, 2);
    ui.wx_temp = theme_text(top, TEXT_FIGURE, "");
    ui.wx_word = theme_text(box, TEXT_VALUE, "");
    ui.wx_range = theme_text(box, TEXT_BODY, "");
    lv_obj_set_width(ui.wx_word, lv_pct(100));
    lv_label_set_long_mode(ui.wx_word, LV_LABEL_LONG_MODE_DOTS);
    return box;
}

static void today_update(void)
{
    if (!ui.wx_shown || lv_tick_elaps(ui.wx_at) >= WEATHER_REFRESH_MS) {
        weather_update();
    }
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
    lv_obj_t *top = widget_row(page);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START);
    lv_obj_t *clock = theme_box(top);
    lv_obj_set_size(clock, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(clock, LV_FLEX_FLOW_COLUMN);
    ui.time = theme_text(clock, TEXT_DISPLAY, "");
    lv_obj_set_style_margin_top(ui.time, 10, 0);
    ui.date = theme_text(clock, TEXT_TITLE, "");
    lv_obj_set_style_margin_top(ui.date, 4, 0);
    ui.wx_box = build_weather(top);
    ui.wx_shown = false;
    widget_spacer(page);
    lv_obj_t *stats = widget_stats_row(page);
    ui.week = widget_stat(stats, "Week", NULL);
    ui.upgraded = widget_stat(stats, "Upgraded", open_upgrades);
    ui.uptime = widget_stat(stats, "Uptime", NULL);
    today_update();
}

static const page_detail_t details[] = {{"upgrades", open_upgrades}, {"forecast", open_forecast}};

const page_t page_today = {
    .key = "today",
    .name = "Today",
    .icon = &ICON_TODAY,
    .build = today_build,
    .update = today_update,
    .update_ms = 1000,
    .details = details,
    .details_count = sizeof details / sizeof details[0],
};
