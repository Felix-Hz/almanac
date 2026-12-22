#include "shell.h"

#include "modal.h"
#include "page.h"
#include "theme.h"

#include <stdio.h>

enum { TAB_WIDTH = 92, PAGES_MAX = 6, ROTATE_CHECK_MS = 1000 };

static struct {
    lv_obj_t *content;
    lv_obj_t *tabs[PAGES_MAX];
    lv_obj_t *counter;
    lv_obj_t *blackout;
    lv_timer_t *update;
    lv_timer_t *rotate;
    size_t current;
    uint32_t shown_at;
} shell;

static void update_tick(lv_timer_t *t)
{
    (void)t;
    pages[shell.current]->update();
}

static void rotate_tick(lv_timer_t *t)
{
    (void)t;
    if (shell_is_off() || modal_is_open()) {
        return;
    }
    if (lv_display_get_inactive_time(NULL) < SHELL_ROTATE_MS ||
        lv_tick_elaps(shell.shown_at) < SHELL_ROTATE_MS) {
        return;
    }
    shell_show((shell.current + 1) % pages_count);
}

static void tab_clicked(lv_event_t *e)
{
    shell_show((size_t)(uintptr_t)lv_event_get_user_data(e));
}

static void screen_off(lv_event_t *e)
{
    (void)e;
    modal_close();
    lv_obj_set_hidden(shell.blackout, false);
    lv_timer_pause(shell.update);
}

static void screen_on(lv_event_t *e)
{
    (void)e;
    lv_obj_set_hidden(shell.blackout, true);
    shell_show(shell.current);
}

static lv_obj_t *nav_button(lv_obj_t *nav, int width, const icon_t *icon)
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

static void build_nav(lv_obj_t *root)
{
    lv_obj_t *nav = theme_box(root);
    lv_obj_add_style(nav, &theme_styles()->nav, 0);
    lv_obj_add_style(nav, &theme_styles()->rule_top, 0);
    lv_obj_set_size(nav, lv_pct(100), THEME_NAV_HEIGHT);
    lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);

    for (size_t i = 0; i < pages_count && i < PAGES_MAX; i++) {
        lv_obj_t *tab = nav_button(nav, TAB_WIDTH, pages[i]->icon);
        theme_text(tab, TEXT_EYEBROW, pages[i]->name);
        lv_obj_add_event_cb(tab, tab_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        shell.tabs[i] = tab;
    }

    lv_obj_t *status = theme_box(nav);
    lv_obj_set_height(status, lv_pct(100));
    lv_obj_set_flex_grow(status, 1);
    lv_obj_set_flex_flow(status, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(status, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_right(status, 12, 0);
    lv_obj_set_style_pad_row(status, 3, 0);
    shell.counter = theme_text(status, TEXT_EYEBROW, "");
    lv_obj_set_style_text_color(shell.counter, theme_palette()->ink2, 0);
    theme_text(status, TEXT_EYEBROW, "Auto \xc2\xb7 30 s");

    lv_obj_t *power = nav_button(nav, THEME_NAV_HEIGHT, &ICON_POWER);
    lv_obj_set_style_pad_top(power, 0, 0);
    lv_obj_set_style_text_color(power, theme_palette()->ink2, 0);
    lv_obj_set_style_border_side(power, LV_BORDER_SIDE_LEFT, 0);
    lv_obj_set_style_border_width(power, 1, 0);
    lv_obj_set_style_border_color(power, theme_palette()->rule, 0);
    lv_obj_add_event_cb(power, screen_off, LV_EVENT_CLICKED, NULL);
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
    lv_obj_add_event_cb(shell.blackout, screen_on, LV_EVENT_CLICKED, NULL);
}

void shell_create(lv_obj_t *screen)
{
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

    build_nav(screen);
    build_blackout(screen);

    shell.update = lv_timer_create(update_tick, 1000, NULL);
    shell.rotate = lv_timer_create(rotate_tick, ROTATE_CHECK_MS, NULL);
    shell_show(0);
}

void shell_show(size_t index)
{
    if (index >= pages_count) {
        return;
    }
    modal_close();
    lv_obj_remove_state(shell.tabs[shell.current], LV_STATE_CHECKED);
    shell.current = index;
    lv_obj_add_state(shell.tabs[index], LV_STATE_CHECKED);

    shell.shown_at = lv_tick_get();
    lv_obj_clean(shell.content);
    pages[index]->build(shell.content);

    char counter[48];
    snprintf(counter, sizeof counter, "%zu of %zu", index + 1, pages_count);
    theme_text_set(shell.counter, TEXT_EYEBROW, counter);

    if (pages[index]->update != NULL && pages[index]->update_ms > 0) {
        lv_timer_set_period(shell.update, pages[index]->update_ms);
        lv_timer_resume(shell.update);
    } else {
        lv_timer_pause(shell.update);
    }
}

size_t shell_current(void)
{
    return shell.current;
}

bool shell_is_off(void)
{
    return !lv_obj_is_hidden(shell.blackout);
}
