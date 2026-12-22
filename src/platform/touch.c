#include "platform/touch.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { SCROLL_LIMIT_PX = 14 };

static struct {
    int fd;
    touch_options_t opts;
    touch_state_t state;
} touch = {.fd = -1};

static void drain_events(void)
{
    struct input_event ev[16];
    ssize_t n;
    while ((n = read(touch.fd, ev, sizeof ev)) > 0) {
        for (size_t i = 0; i < (size_t)n / sizeof ev[0]; i++) {
            const struct input_event *e = &ev[i];
            if (e->type == EV_ABS && e->code == ABS_X) {
                touch_state_abs_x(&touch.state, e->value);
            } else if (e->type == EV_ABS && e->code == ABS_Y) {
                touch_state_abs_y(&touch.state, e->value);
            } else if (e->type == EV_KEY && e->code == BTN_TOUCH) {
                touch_state_button(&touch.state, e->value != 0);
            } else if (e->type == EV_SYN && e->code == SYN_REPORT) {
                if (touch_state_sync(&touch.state) && touch.opts.debug) {
                    fprintf(stderr, "touch raw x=%d y=%d\n", touch.state.raw_x,
                            touch.state.raw_y);
                }
            } else if (e->type == EV_SYN && e->code == SYN_DROPPED) {
                touch_state_reset(&touch.state);
            }
        }
    }
}

static touch_rotation_t rotation_of(lv_display_t *disp)
{
    switch (lv_display_get_rotation(disp)) {
    case LV_DISPLAY_ROTATION_90:
        return TOUCH_ROT_90;
    case LV_DISPLAY_ROTATION_180:
        return TOUCH_ROT_180;
    case LV_DISPLAY_ROTATION_270:
        return TOUCH_ROT_270;
    default:
        return TOUCH_ROT_0;
    }
}

static void touch_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    drain_events();
    lv_display_t *disp = lv_indev_get_display(indev);
    int32_t w = lv_display_get_horizontal_resolution(disp);
    int32_t h = lv_display_get_vertical_resolution(disp);
    touch_point_t screen = touch_map(&touch.opts, touch.state.raw_x, touch.state.raw_y, w, h);
    // LVGL rotates pointer input itself, so it expects panel-native coordinates.
    touch_point_t native = touch_to_native(rotation_of(disp), w, h, screen);
    data->point.x = native.x;
    data->point.y = native.y;
    data->state = touch_state_take_pressed(&touch.state) ? LV_INDEV_STATE_PRESSED
                                                         : LV_INDEV_STATE_RELEASED;
}

lv_indev_t *touch_create(const char *path, const touch_options_t *opts)
{
    touch.fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (touch.fd < 0) {
        fprintf(stderr, "touch: %s: %s\n", path, strerror(errno));
        return NULL;
    }
    touch.opts = *opts;
    touch_state_reset(&touch.state);
    if (opts->debug) {
        fprintf(stderr, "touch cal x %d..%d y %d..%d%s%s%s\n", opts->x_min, opts->x_max,
                opts->y_min, opts->y_max, opts->swap_xy ? " swap" : "",
                opts->invert_x ? " invx" : "", opts->invert_y ? " invy" : "");
    }
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read);
    lv_indev_set_scroll_limit(indev, SCROLL_LIMIT_PX);
    return indev;
}
