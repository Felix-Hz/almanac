#include "platform/touch.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { CAL_X_MIN = 220, CAL_X_MAX = 3960, CAL_Y_MIN = 320, CAL_Y_MAX = 3780 };

typedef struct {
    int fd;
    touch_options_t opts;
    int pending_x, pending_y;
    bool pending_down;
    int raw_x, raw_y;
    bool down;
    bool tap_unreported;
} touch_t;

static touch_t touch = {.fd = -1};

int touch_options_parse(const char *spec, touch_options_t *out)
{
    *out = (touch_options_t){.invert_x = true,
                             .x_min = CAL_X_MIN,
                             .x_max = CAL_X_MAX,
                             .y_min = CAL_Y_MIN,
                             .y_max = CAL_Y_MAX};
    if (spec == NULL) {
        return 0;
    }
    char buf[64];
    size_t len = strlen(spec);
    if (len >= sizeof buf) {
        return -EINVAL;
    }
    memcpy(buf, spec, len + 1);
    char *save = NULL;
    for (char *tok = strtok_r(buf, ",", &save); tok != NULL; tok = strtok_r(NULL, ",", &save)) {
        if (strcmp(tok, "swap") == 0) {
            out->swap_xy = true;
        } else if (strcmp(tok, "invx") == 0) {
            out->invert_x = !out->invert_x;
        } else if (strcmp(tok, "invy") == 0) {
            out->invert_y = !out->invert_y;
        } else if (strcmp(tok, "debug") == 0) {
            out->debug = true;
        } else if (sscanf(tok, "cal=%d:%d:%d:%d", &out->x_min, &out->x_max, &out->y_min,
                          &out->y_max) == 4) {
            if (out->x_min >= out->x_max || out->y_min >= out->y_max) {
                return -EINVAL;
            }
        } else {
            return -EINVAL;
        }
    }
    return 0;
}

static int32_t scale(int raw, int lo, int hi, int32_t size, bool invert)
{
    int v = raw < lo ? lo : raw > hi ? hi : raw;
    int32_t p = (int32_t)((long)(v - lo) * (size - 1) / (hi - lo));
    return invert ? size - 1 - p : p;
}

static void apply_report(void)
{
    if (touch.pending_down) {
        touch.raw_x = touch.pending_x;
        touch.raw_y = touch.pending_y;
        if (!touch.down) {
            touch.tap_unreported = true;
            if (touch.opts.debug) {
                fprintf(stderr, "touch raw x=%d y=%d\n", touch.raw_x, touch.raw_y);
            }
        }
    }
    touch.down = touch.pending_down;
}

static void drain_events(void)
{
    struct input_event ev[16];
    ssize_t n;
    while ((n = read(touch.fd, ev, sizeof ev)) > 0) {
        for (size_t i = 0; i < (size_t)n / sizeof ev[0]; i++) {
            const struct input_event *e = &ev[i];
            if (e->type == EV_ABS && e->code == ABS_X) {
                touch.pending_x = e->value;
            } else if (e->type == EV_ABS && e->code == ABS_Y) {
                touch.pending_y = e->value;
            } else if (e->type == EV_KEY && e->code == BTN_TOUCH) {
                touch.pending_down = e->value != 0;
            } else if (e->type == EV_SYN && e->code == SYN_REPORT) {
                apply_report();
            }
        }
    }
}

static lv_point_t to_native(lv_display_rotation_t rotation, int32_t w, int32_t h, lv_point_t p)
{
    switch (rotation) {
    case LV_DISPLAY_ROTATION_90:
        return (lv_point_t){.x = p.y, .y = w - 1 - p.x};
    case LV_DISPLAY_ROTATION_180:
        return (lv_point_t){.x = w - 1 - p.x, .y = h - 1 - p.y};
    case LV_DISPLAY_ROTATION_270:
        return (lv_point_t){.x = h - 1 - p.y, .y = p.x};
    default:
        return p;
    }
}

static void touch_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    drain_events();

    lv_display_t *disp = lv_indev_get_display(indev);
    int32_t w = lv_display_get_horizontal_resolution(disp);
    int32_t h = lv_display_get_vertical_resolution(disp);
    const touch_options_t *o = &touch.opts;
    int rx = o->swap_xy ? touch.raw_y : touch.raw_x;
    int ry = o->swap_xy ? touch.raw_x : touch.raw_y;
    lv_point_t screen = {
        .x = scale(rx, o->x_min, o->x_max, w, o->invert_x),
        .y = scale(ry, o->y_min, o->y_max, h, o->invert_y),
    };
    // LVGL rotates pointer input itself, so it expects panel-native coordinates.
    data->point = to_native(lv_display_get_rotation(disp), w, h, screen);

    bool pressed = touch.down || touch.tap_unreported;
    touch.tap_unreported = false;
    data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

lv_indev_t *touch_create(const char *path, const touch_options_t *opts)
{
    touch.fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (touch.fd < 0) {
        fprintf(stderr, "touch: %s: %s\n", path, strerror(errno));
        return NULL;
    }
    touch.opts = *opts;
    if (opts->debug) {
        fprintf(stderr, "touch cal x %d..%d y %d..%d\n", opts->x_min, opts->x_max, opts->y_min,
                opts->y_max);
    }
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read);
    return indev;
}
