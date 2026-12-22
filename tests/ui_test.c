#include "check.h"
#include "modal.h"
#include "page.h"
#include "platform/touch_map.h"
#include "launcher.h"
#include "shell.h"
#include "source.h"
#include "theme.h"

#include <stdlib.h>

enum { W = 480, H = 320, FRAME_MS = 20 };

static uint8_t draw_buf[W * 40 * 2];
static uint32_t now_ms;
static touch_state_t touch;
static bool glass_flipped;
static const touch_options_t identity = {.x_min = 0, .x_max = W - 1, .y_min = 0, .y_max = H - 1};

static uint32_t tick(void)
{
    return now_ms;
}

static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *p)
{
    (void)a;
    (void)p;
    lv_display_flush_ready(d);
}

static void read_finger(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    touch_point_t n = touch_native(&identity, touch.raw_x, touch.raw_y, W, H);
    data->point.x = n.x;
    data->point.y = n.y;
    data->state = touch_state_take_pressed(&touch) ? LV_INDEV_STATE_PRESSED
                                                   : LV_INDEV_STATE_RELEASED;
}

// x and y are where the control appears; on a flipped screen the finger lands on the opposite
// side of the glass from where it would in the normal orientation.
static void finger_at(int32_t x, int32_t y)
{
    touch_state_abs_x(&touch, glass_flipped ? W - 1 - x : x);
    touch_state_abs_y(&touch, glass_flipped ? H - 1 - y : y);
    touch_state_button(&touch, true);
    touch_state_sync(&touch);
}

static void finger_up(void)
{
    touch_state_button(&touch, false);
    touch_state_sync(&touch);
}

static void run_ms(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += FRAME_MS) {
        now_ms += FRAME_MS;
        lv_timer_handler();
    }
}

static void tap(int32_t x, int32_t y)
{
    finger_at(x, y);
    run_ms(100);
    finger_up();
    run_ms(100);
}

static void drag(int32_t x, int32_t y0, int32_t y1)
{
    finger_at(x, y0);
    run_ms(60);
    for (int i = 1; i <= 10; i++) {
        finger_at(x, y0 + (y1 - y0) * i / 10);
        run_ms(FRAME_MS * 2);
    }
    finger_up();
    run_ms(100);
}

static bool modal_title_starts(const char *prefix)
{
    lv_obj_t *top = lv_layer_top();
    if (!modal_is_open() || lv_obj_get_child_count(top) == 0) {
        return false;
    }
    lv_obj_t *header = lv_obj_get_child(lv_obj_get_child(top, 0), 0);
    const char *title = lv_label_get_text(lv_obj_get_child(header, 0));
    return strncmp(title, prefix, strlen(prefix)) == 0;
}

static const int32_t TAB_X[] = {46, 138, 230};
static const int32_t WIFI_Y = 134, SPEED_Y = 170, TRAFFIC_Y = 205, ERRORS_Y = 241;
static const int32_t NAV_Y = 296;
static const int32_t POWER_X = 456;
static const int32_t ALL_X = 304;
static const int32_t CHOICE_X[] = {151, 241, 331, 420};
static const int32_t ROTATE_Y = 54, OFF_Y = 100, PINS_Y = 146, SCREEN_Y = 192, UPDATES_Y = 238;
static const int32_t NORMAL_X = 196, FLIPPED_X = 374, CHECK_NOW_X = 374;
enum { ROTATE_MS = 30000 };

static int fake_minute;

static int minute_now(void)
{
    return fake_minute;
}

static size_t opened = SIZE_MAX;

static void record_open(size_t index)
{
    opened = index;
}

static void hdrag(int32_t y, int32_t x0, int32_t x1)
{
    finger_at(x0, y);
    run_ms(60);
    for (int i = 1; i <= 10; i++) {
        finger_at(x0 + (x1 - x0) * i / 10, y);
        run_ms(FRAME_MS * 2);
    }
    finger_up();
    run_ms(600);
}

int main(void)
{
    setenv("TZ", "Pacific/Auckland", 1);
    lv_init();
    lv_tick_set_cb(tick);
    lv_display_t *disp = lv_display_create(H, W);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof draw_buf, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush);
    lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_90);
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, read_finger);

    touch_state_reset(&touch);
    theme_init();
    shell_create(lv_screen_active());
    run_ms(200);
    CHECK(shell_current() == 0);

    // Tabs select their page, through the rotated display as on the panel.
    for (size_t i = 0; i < 3; i++) {
        tap(TAB_X[i], NAV_Y);
        CHECK(shell_current() == i);
    }
    tap(TAB_X[0], NAV_Y);
    CHECK(shell_current() == 0);

    // A tap on the page itself changes nothing.
    tap(240, 120);
    CHECK(shell_current() == 0 && !modal_is_open() && !shell_is_off());

    // Power blanks the screen, and the wake tap does not reach the control under it.
    tap(POWER_X, NAV_Y);
    CHECK(shell_is_off());
    tap(TAB_X[2], NAV_Y);
    CHECK(!shell_is_off());
    CHECK(shell_current() == 0);

    // Today's Upgraded cell opens its table; Close closes it.
    tap(240, 245);
    CHECK(modal_title_starts("UPGRADED THIS WEEK"));
    tap(440, 22);
    CHECK(!modal_is_open());

    // Network rows open the devices, 7-day and errors tables.
    tap(TAB_X[2], NAV_Y);
    CHECK(shell_current() == 2);
    lv_obj_update_layout(lv_screen_active());
    tap(240, SPEED_Y);
    CHECK(modal_title_starts("LAST 7 DAYS"));
    tap(440, 22);
    CHECK(!modal_is_open());
    tap(240, TRAFFIC_Y);
    CHECK(modal_title_starts("LAST 7 DAYS"));
    tap(440, 22);
    tap(240, WIFI_Y);
    CHECK(modal_title_starts("DEVICES CONNECTED"));

    // Dragging scrolls the table without closing it or pressing anything.
    lv_obj_t *body = lv_obj_get_child(lv_obj_get_child(lv_layer_top(), 0), 2);
    CHECK(lv_obj_get_scroll_y(body) == 0);
    drag(240, 250, 90);
    CHECK(modal_title_starts("DEVICES CONNECTED"));
    CHECK(lv_obj_get_scroll_y(body) > 0);
    tap(440, 22);
    CHECK(!modal_is_open());
    tap(240, ERRORS_Y);
    CHECK(modal_title_starts("ROUTER ERRORS"));

    // Pages do not turn while a table is open, nor while the screen is off.
    run_ms(ROTATE_MS + 5000);
    CHECK(modal_is_open() && shell_current() == 2);
    tap(440, 22);
    tap(POWER_X, NAV_Y);
    run_ms(ROTATE_MS + 5000);
    CHECK(shell_is_off() && shell_current() == 2);
    tap(240, 160);
    CHECK(!shell_is_off());

    // Pages turn after 30 s without a touch, and a touch postpones it.
    run_ms(ROTATE_MS - 10000);
    tap(240, 60);
    CHECK(!modal_is_open());
    run_ms(15000);
    CHECK(shell_current() == 2);
    run_ms(ROTATE_MS);
    CHECK(shell_current() == 0);

    // A tap that starts and ends between two polls still selects the tab.
    finger_at(TAB_X[1], NAV_Y);
    finger_up();
    run_ms(100);
    CHECK(shell_current() == 1);

    // The weather block opens the forecast.
    tap(TAB_X[0], NAV_Y);
    tap(400, 80);
    CHECK(modal_title_starts("AUCKLAND FORECAST"));
    tap(440, 22);

    // All opens the launcher, and its tiles open pages that have no tab.
    tap(ALL_X, NAV_Y);
    CHECK(shell_current() == SHELL_LAUNCHER);
    tap(408, 75);
    CHECK(shell_current() == 3);

    // Settings: rotation off holds the page; 15 s turns to the next pinned page.
    tap(CHOICE_X[0], ROTATE_Y);
    CHECK(shell_settings()->rotate_s == 0);
    run_ms(ROTATE_MS * 2);
    CHECK(shell_current() == 3);
    tap(CHOICE_X[1], ROTATE_Y);
    CHECK(shell_settings()->rotate_s == 15);
    run_ms(16000);
    CHECK(shell_current() == 0);

    // Pinning Settings gives it a tab; the bar then fits four.
    tap(ALL_X, NAV_Y);
    tap(408, 75);
    tap(CHOICE_X[3], PINS_Y);
    CHECK(shell_settings()->pinned == 0xF);
    tap(47, NAV_Y);
    CHECK(shell_current() == 0);
    tap(329, NAV_Y);
    CHECK(shell_current() == 3);

    // The last page on the bar cannot be unpinned, and a fifth is refused.
    tap(CHOICE_X[0], PINS_Y);
    tap(CHOICE_X[1], PINS_Y);
    tap(CHOICE_X[2], PINS_Y);
    CHECK(shell_settings()->pinned == 0x8);
    tap(CHOICE_X[3], PINS_Y);
    CHECK(shell_settings()->pinned == 0x8);
    tap(CHOICE_X[0], PINS_Y);
    tap(CHOICE_X[1], PINS_Y);
    tap(CHOICE_X[2], PINS_Y);
    tap(CHOICE_X[3], PINS_Y);
    CHECK(shell_settings()->pinned == 0x7);

    // What Settings shows is what was saved.
    tap(CHOICE_X[2], OFF_Y);
    static const char *const keys[] = {"today", "system", "network", "settings"};
    settings_t saved;
    source_settings_load(&saved, keys, 4);
    CHECK(saved.rotate_s == 15 && saved.pinned == 0x7);
    CHECK(saved.off_start_min == 23 * 60 && saved.off_end_min == 7 * 60);

    // In the off window the screen sleeps after a minute idle, a tap wakes it for another
    // minute, and it wakes by itself when the window ends.
    settings_t s = saved;
    s.rotate_s = 0;
    CHECK(shell_apply_settings(&s) == 0);
    shell_set_minute_source(minute_now);
    fake_minute = 12 * 60;
    run_ms(SHELL_IDLE_OFF_MS + 2000);
    CHECK(!shell_is_off());
    fake_minute = 23 * 60 + 5;
    run_ms(SHELL_IDLE_OFF_MS / 2);
    CHECK(shell_is_off());
    tap(240, 160);
    CHECK(!shell_is_off());
    run_ms(SHELL_IDLE_OFF_MS / 2);
    CHECK(!shell_is_off());
    run_ms(SHELL_IDLE_OFF_MS / 2 + 2000);
    CHECK(shell_is_off());
    fake_minute = 7 * 60;
    run_ms(2000);
    CHECK(!shell_is_off());
    // Power off by hand stays off when the window ends.
    tap(60, 20);
    fake_minute = 23 * 60 + 5;
    run_ms(2000);
    CHECK(!shell_is_off());
    tap(POWER_X, NAV_Y);
    CHECK(shell_is_off());
    fake_minute = 7 * 60;
    run_ms(2000);
    CHECK(shell_is_off());
    tap(240, 160);
    CHECK(shell_current() == 3 && shell_settings()->pinned == 0x7);

    // Flipped turns the picture half a turn, saves, and taps follow what is on screen.
    tap(ALL_X, NAV_Y);
    tap(408, 75);
    CHECK(shell_current() == 3);
    tap(FLIPPED_X, SCREEN_Y);
    CHECK(shell_settings()->flipped);
    CHECK(lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_270);
    source_settings_load(&saved, keys, 4);
    CHECK(saved.flipped);
    tap(TAB_X[1], NAV_Y);
    CHECK(shell_current() == 3);
    glass_flipped = true;
    tap(TAB_X[1], NAV_Y);
    CHECK(shell_current() == 1);
    tap(ALL_X, NAV_Y);
    tap(408, 75);
    CHECK(shell_current() == 3);
    tap(NORMAL_X, SCREEN_Y);
    CHECK(!shell_settings()->flipped);
    CHECK(lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_90);
    glass_flipped = false;

    // Check now asks the updater once; another tap within a minute does not ask again.
    update_status_t update;
    source_update_status(&update);
    CHECK(update.state == UPDATE_CURRENT);
    tap(CHECK_NOW_X, UPDATES_Y);
    source_update_status(&update);
    CHECK(update.state == UPDATE_CHECKING);
    run_ms(4000);
    source_update_status(&update);
    CHECK(update.state == UPDATE_CURRENT);
    tap(CHECK_NOW_X, UPDATES_Y);
    source_update_status(&update);
    CHECK(update.state == UPDATE_CURRENT);
    run_ms(60000);
    tap(CHECK_NOW_X, UPDATES_Y);
    source_update_status(&update);
    CHECK(update.state == UPDATE_CHECKING);
    CHECK(shell_current() == 3 && !shell_is_off());

    // With more pages than fit, the launcher swipes to the next screen of tiles.
    static launcher_entry_t many[10];
    for (size_t i = 0; i < 10; i++) {
        many[i] = (launcher_entry_t){"Page", &ICON_ALL};
    }
    lv_obj_t *main_screen = lv_screen_active();
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);
    lv_screen_load(scr);
    lv_obj_t *launcher = launcher_create(scr, many, 10, record_open);
    run_ms(100);
    CHECK(launcher_screen(launcher) == 0);
    hdrag(150, 420, 60);
    CHECK(launcher_screen(launcher) == 1);
    CHECK(opened == SIZE_MAX);
    tap(60, 80);
    CHECK(opened == 8);
    hdrag(150, 60, 420);
    CHECK(launcher_screen(launcher) == 0);
    lv_screen_load(main_screen);

    return CHECK_DONE();
}
