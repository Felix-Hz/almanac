#include "shell.h"

#include "launcher.h"
#include "modal.h"
#include "page.h"
#include "source.h"
#include "theme.h"
#include "widgets.h"

#include <stdio.h>
#include <time.h>

enum {
    TAB_WIDTH = 92,
    ALL_WIDTH = 56,
    PAGES_MAX = 32,
    SCHEDULE_CHECK_MS = 1000,
    SOURCE_TICK_MS = 10000,
};

static struct {
    lv_obj_t *content;
    lv_obj_t *nav;
    lv_obj_t *tabs[PAGES_MAX];
    lv_obj_t *all;
    lv_obj_t *counter, *mode;
    lv_obj_t *blackout;
    lv_timer_t *update;
    lv_timer_t *tick;
    size_t current;
    uint32_t shown_at;
    settings_t settings;
    const char *keys[PAGES_MAX];
    shell_minute_fn minute;
    bool in_window, off_by_schedule;
    lv_display_rotation_t base_rotation;
} shell;

static int local_minute(void)
{
    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);
    return t.tm_hour * 60 + t.tm_min;
}

static void apply_orientation(void)
{
    lv_display_t *disp = lv_display_get_default();
    if (disp == NULL) {
        return;
    }
    lv_display_rotation_t want =
        shell.settings.flipped ? (lv_display_rotation_t)((shell.base_rotation + 2) % 4)
                               : shell.base_rotation;
    if (lv_display_get_rotation(disp) != want) {
        lv_display_set_rotation(disp, want);
        lv_obj_invalidate(lv_screen_active());
    }
}

static bool pinned(size_t i)
{
    return i < PAGES_MAX && (shell.settings.pinned & (1u << i)) != 0;
}

static void set_off(bool off)
{
    if (off) {
        modal_close();
        lv_obj_set_hidden(shell.blackout, false);
        lv_timer_pause(shell.update);
    } else {
        lv_obj_set_hidden(shell.blackout, true);
        if (shell.current == SHELL_LAUNCHER) {
            shell_show_launcher();
        } else {
            shell_show(shell.current);
        }
    }
}

static void update_tick(lv_timer_t *t)
{
    (void)t;
    if (shell.current != SHELL_LAUNCHER) {
        pages[shell.current]->update();
    }
}

static size_t next_pinned(void)
{
    size_t start = shell.current == SHELL_LAUNCHER ? pages_count - 1 : shell.current;
    for (size_t step = 1; step <= pages_count; step++) {
        size_t i = (start + step) % pages_count;
        if (pinned(i)) {
            return i;
        }
    }
    return 0;
}

static void check_schedule(uint32_t idle)
{
    bool window = settings_off_now(&shell.settings, shell.minute());
    if (window && !shell_is_off() && idle >= SHELL_IDLE_OFF_MS) {
        set_off(true);
        shell.off_by_schedule = true;
    } else if (!window && shell.in_window && shell.off_by_schedule && shell_is_off()) {
        set_off(false);
    }
    if (!shell_is_off()) {
        shell.off_by_schedule = false;
    }
    shell.in_window = window;
}

static void tick(lv_timer_t *t)
{
    (void)t;
    uint32_t idle = lv_display_get_inactive_time(NULL);
    check_schedule(idle);
    uint32_t period = (uint32_t)shell.settings.rotate_s * 1000u;
    if (period == 0 || shell_is_off() || modal_is_open()) {
        return;
    }
    if (idle < period || lv_tick_elaps(shell.shown_at) < period) {
        return;
    }
    shell_show(next_pinned());
}

static void source_ticked(lv_timer_t *t)
{
    (void)t;
    source_tick();
}

static void tab_clicked(lv_event_t *e)
{
    shell_show((size_t)(uintptr_t)lv_event_get_user_data(e));
}

static void all_clicked(lv_event_t *e)
{
    (void)e;
    shell_show_launcher();
}

static void power_clicked(lv_event_t *e)
{
    (void)e;
    set_off(true);
}

static void blackout_clicked(lv_event_t *e)
{
    (void)e;
    set_off(false);
}

static lv_obj_t *nav_button(lv_obj_t *nav, int32_t width, const icon_t *icon)
{
    lv_obj_t *b = theme_box(nav);
    lv_obj_set_clickable(b, true);
    lv_obj_add_style(b, &theme_styles()->tab, 0);
    lv_obj_add_style(b, &theme_styles()->pressed, LV_STATE_PRESSED);
    lv_obj_add_style(b, &theme_styles()->tab_checked, LV_STATE_CHECKED);
    lv_obj_set_size(b, width, lv_pct(100));
    lv_obj_set_flex_flow(b, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(b, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    icon_create(b, icon);
    return b;
}

static void divider_left(lv_obj_t *b)
{
    lv_obj_set_style_border_side(b, LV_BORDER_SIDE_LEFT, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_border_color(b, theme_palette()->rule, 0);
}

static void set_counter(void)
{
    if (shell.counter == NULL) {
        return;
    }
    char text[48];
    if (shell.current == SHELL_LAUNCHER) {
        snprintf(text, sizeof text, "All pages");
    } else if (!pinned(shell.current)) {
        snprintf(text, sizeof text, "%s", pages[shell.current]->name);
    } else {
        size_t at = 0, of = 0;
        for (size_t i = 0; i < pages_count; i++) {
            of += pinned(i);
            at += pinned(i) && i <= shell.current;
        }
        snprintf(text, sizeof text, "%zu of %zu", at, of);
    }
    theme_text_set(shell.counter, TEXT_EYEBROW, text);
    char mode[32];
    if (shell.settings.rotate_s > 0) {
        snprintf(mode, sizeof mode, "Auto \xc2\xb7 %d s", shell.settings.rotate_s);
    } else {
        snprintf(mode, sizeof mode, "Auto off");
    }
    theme_text_set(shell.mode, TEXT_EYEBROW, mode);
}

static void mark_checked(void)
{
    for (size_t i = 0; i < pages_count && i < PAGES_MAX; i++) {
        if (shell.tabs[i] != NULL) {
            lv_obj_set_state(shell.tabs[i], LV_STATE_CHECKED, i == shell.current);
        }
    }
    lv_obj_set_state(shell.all, LV_STATE_CHECKED, shell.current == SHELL_LAUNCHER);
}

static void build_nav(void)
{
    lv_obj_clean(shell.nav);
    int count = settings_pin_count(shell.settings.pinned);
    bool room = count < SETTINGS_PIN_MAX;
    int32_t tab_w = room ? TAB_WIDTH
                         : (THEME_WIDTH - ALL_WIDTH - THEME_NAV_HEIGHT) / SETTINGS_PIN_MAX;

    for (size_t i = 0; i < pages_count && i < PAGES_MAX; i++) {
        shell.tabs[i] = NULL;
        if (!pinned(i)) {
            continue;
        }
        lv_obj_t *tab = nav_button(shell.nav, tab_w, pages[i]->icon);
        theme_text(tab, TEXT_TAB, pages[i]->name);
        lv_obj_add_event_cb(tab, tab_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        shell.tabs[i] = tab;
    }
    shell.all = nav_button(shell.nav, ALL_WIDTH, &ICON_ALL);
    lv_obj_add_event_cb(shell.all, all_clicked, LV_EVENT_CLICKED, NULL);

    lv_obj_t *status = theme_box(shell.nav);
    lv_obj_set_height(status, lv_pct(100));
    lv_obj_set_flex_grow(status, 1);
    lv_obj_set_flex_flow(status, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(status, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_right(status, 12, 0);
    lv_obj_set_style_pad_row(status, 3, 0);
    shell.counter = shell.mode = NULL;
    if (room) {
        shell.counter = theme_text(status, TEXT_EYEBROW, "");
        lv_obj_set_style_text_color(shell.counter, theme_palette()->ink2, 0);
        shell.mode = theme_text(status, TEXT_EYEBROW, "");
    }

    lv_obj_t *power = nav_button(shell.nav, THEME_NAV_HEIGHT, &ICON_POWER);
    lv_obj_set_style_text_color(power, theme_palette()->ink2, 0);
    divider_left(power);
    lv_obj_add_event_cb(power, power_clicked, LV_EVENT_CLICKED, NULL);

    mark_checked();
    set_counter();
}

static void build_blackout(lv_obj_t *screen)
{
    shell.blackout = theme_box(screen);
    lv_obj_set_clickable(shell.blackout, true);
    lv_obj_set_hidden(shell.blackout, true);
    lv_obj_set_ignore_layout(shell.blackout, true);
    lv_obj_set_size(shell.blackout, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(shell.blackout, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(shell.blackout, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(shell.blackout, blackout_clicked, LV_EVENT_CLICKED, NULL);
}

void shell_create(lv_obj_t *screen)
{
    for (size_t i = 0; i < pages_count && i < PAGES_MAX; i++) {
        shell.keys[i] = pages[i]->key;
    }
    size_t key_count = pages_count < PAGES_MAX ? pages_count : PAGES_MAX;
    source_settings_load(&shell.settings, shell.keys, key_count);
    if (shell.minute == NULL) {
        shell.minute = local_minute;
    }
    lv_display_t *disp = lv_display_get_default();
    shell.base_rotation = disp != NULL ? lv_display_get_rotation(disp) : LV_DISPLAY_ROTATION_0;
    apply_orientation();

    lv_obj_add_style(screen, &theme_styles()->screen, 0);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);

    shell.content = theme_box(screen);
    lv_obj_set_width(shell.content, lv_pct(100));
    lv_obj_set_flex_grow(shell.content, 1);
    lv_obj_set_flex_flow(shell.content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(shell.content, THEME_PAD_X, 0);
    lv_obj_set_style_pad_top(shell.content, THEME_PAD_TOP, 0);
    lv_obj_set_style_pad_bottom(shell.content, THEME_PAD_BOTTOM, 0);

    shell.nav = theme_box(screen);
    lv_obj_add_style(shell.nav, &theme_styles()->nav, 0);
    lv_obj_add_style(shell.nav, &theme_styles()->rule_top, 0);
    lv_obj_set_size(shell.nav, lv_pct(100), THEME_NAV_HEIGHT);
    lv_obj_set_flex_flow(shell.nav, LV_FLEX_FLOW_ROW);

    build_blackout(screen);
    shell.update = lv_timer_create(update_tick, 1000, NULL);
    shell.tick = lv_timer_create(tick, SCHEDULE_CHECK_MS, NULL);
    lv_timer_create(source_ticked, SOURCE_TICK_MS, NULL);
    shell.current = SHELL_LAUNCHER;
    shell.current = next_pinned();
    build_nav();
    shell_show(shell.current);
}

static void begin_view(size_t index)
{
    modal_close();
    shell.current = index;
    shell.shown_at = lv_tick_get();
    lv_obj_clean(shell.content);
    mark_checked();
    set_counter();
}

void shell_show(size_t index)
{
    if (index >= pages_count) {
        return;
    }
    begin_view(index);
    pages[index]->build(shell.content);
    if (pages[index]->update != NULL && pages[index]->update_ms > 0) {
        lv_timer_set_period(shell.update, pages[index]->update_ms);
        lv_timer_resume(shell.update);
    } else {
        lv_timer_pause(shell.update);
    }
}

static void launcher_open(size_t index)
{
    shell_show(index);
}

void shell_show_launcher(void)
{
    begin_view(SHELL_LAUNCHER);
    lv_timer_pause(shell.update);
    widget_page_header(shell.content, 0, "All", NULL);
    static launcher_entry_t entries[PAGES_MAX];
    size_t n = pages_count < PAGES_MAX ? pages_count : PAGES_MAX;
    for (size_t i = 0; i < n; i++) {
        entries[i] = (launcher_entry_t){pages[i]->name, pages[i]->icon};
    }
    launcher_create(shell.content, entries, n, launcher_open);
}

size_t shell_current(void)
{
    return shell.current;
}

bool shell_is_off(void)
{
    return !lv_obj_is_hidden(shell.blackout);
}

const settings_t *shell_settings(void)
{
    return &shell.settings;
}

int shell_apply_settings(const settings_t *s)
{
    if (s->pinned == 0 || settings_pin_count(s->pinned) > SETTINGS_PIN_MAX ||
        !settings_rotate_valid(s->rotate_s)) {
        return -1;
    }
    bool nav_changed = s->pinned != shell.settings.pinned;
    shell.settings = *s;
    size_t key_count = pages_count < PAGES_MAX ? pages_count : PAGES_MAX;
    int err = source_settings_save(&shell.settings, shell.keys, key_count);
    apply_orientation();
    if (nav_changed) {
        build_nav();
    } else {
        set_counter();
    }
    return err;
}

void shell_set_minute_source(shell_minute_fn fn)
{
    shell.minute = fn != NULL ? fn : local_minute;
}
