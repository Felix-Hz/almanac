#include "page.h"
#include "shell.h"
#include "theme.h"
#include "widgets.h"

enum { LABEL_COLUMN = 92, ROW_GAP = 10 };

static const int ROTATE_S[] = {0, 15, 30, 60};
static const char *const ROTATE_LABELS[] = {"Off", "15 s", "30 s", "60 s"};

static const struct {
    int start, end;
} OFF_WINDOWS[] = {{SETTINGS_OFF, SETTINGS_OFF}, {22 * 60, 6 * 60}, {23 * 60, 7 * 60},
                   {0, 7 * 60}};
static const char *const OFF_LABELS[] = {"Never", "22\xe2\x80\x93" "06", "23\xe2\x80\x93" "07",
                                         "00\xe2\x80\x93" "07"};

static struct {
    lv_obj_t *rotate, *off, *pins, *note;
} ui;

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static void refresh(void)
{
    const settings_t *s = shell_settings();
    uint32_t rotate = 0, off = 0;
    for (size_t i = 0; i < COUNT(ROTATE_S); i++) {
        rotate |= (uint32_t)(ROTATE_S[i] == s->rotate_s) << i;
    }
    for (size_t i = 0; i < COUNT(OFF_WINDOWS); i++) {
        off |= (uint32_t)(OFF_WINDOWS[i].start == s->off_start_min &&
                          (OFF_WINDOWS[i].start == SETTINGS_OFF ||
                           OFF_WINDOWS[i].end == s->off_end_min))
               << i;
    }
    widget_choice_set(ui.rotate, rotate);
    widget_choice_set(ui.off, off);
    widget_choice_set(ui.pins, s->pinned);
}

static void apply(const settings_t *next, const char *refused)
{
    bool ok = shell_apply_settings(next) == 0;
    theme_text_set(ui.note, TEXT_EYEBROW, ok ? "Saved" : refused);
    theme_text_alert(ui.note, TEXT_EYEBROW, !ok);
    refresh();
}

static void rotate_chosen(lv_obj_t *group, size_t index)
{
    (void)group;
    settings_t s = *shell_settings();
    s.rotate_s = ROTATE_S[index];
    apply(&s, "Applied until restart, not saved");
}

static void off_chosen(lv_obj_t *group, size_t index)
{
    (void)group;
    settings_t s = *shell_settings();
    s.off_start_min = OFF_WINDOWS[index].start;
    s.off_end_min = OFF_WINDOWS[index].end;
    apply(&s, "Applied until restart, not saved");
}

static void pin_chosen(lv_obj_t *group, size_t index)
{
    (void)group;
    settings_t s = *shell_settings();
    s.pinned ^= 1u << index;
    if (s.pinned == 0) {
        theme_text_set(ui.note, TEXT_EYEBROW, "Keep one page on the bar");
        theme_text_alert(ui.note, TEXT_EYEBROW, true);
        return;
    }
    if (settings_pin_count(s.pinned) > SETTINGS_PIN_MAX) {
        theme_text_set(ui.note, TEXT_EYEBROW, "Up to 4 pages on the bar");
        theme_text_alert(ui.note, TEXT_EYEBROW, true);
        return;
    }
    apply(&s, "Applied until restart, not saved");
}

static lv_obj_t *setting_row(lv_obj_t *page, const char *label)
{
    lv_obj_t *row = widget_row(page);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_margin_top(row, ROW_GAP, 0);
    lv_obj_t *name = theme_text(row, TEXT_EYEBROW, label);
    lv_obj_set_width(name, LABEL_COLUMN);
    return row;
}

static void settings_build(lv_obj_t *page)
{
    widget_page_header(page, 4, "Settings", NULL);
    ui.rotate = widget_choice(setting_row(page, "Auto-rotate"), ROTATE_LABELS, COUNT(ROTATE_LABELS),
                              rotate_chosen);
    ui.off = widget_choice(setting_row(page, "Screen off"), OFF_LABELS, COUNT(OFF_LABELS),
                           off_chosen);
    static const char *names[32];
    size_t n = pages_count < 32 ? pages_count : 32;
    for (size_t i = 0; i < n; i++) {
        names[i] = pages[i]->name;
    }
    ui.pins = widget_choice(setting_row(page, "On the bar"), names, n, pin_chosen);
    widget_spacer(page);
    ui.note = theme_text(page, TEXT_EYEBROW, "Changes save as you tap");
    refresh();
}

const page_t page_settings = {
    .key = "settings",
    .name = "Settings",
    .icon = &ICON_SETTINGS,
    .build = settings_build,
};
