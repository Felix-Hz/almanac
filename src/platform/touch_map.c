#include "platform/touch_map.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

enum { CAL_X_MIN = 220, CAL_X_MAX = 3960, CAL_Y_MIN = 320, CAL_Y_MAX = 3780 };

int touch_options_parse(const char *spec, touch_options_t *out)
{
    *out = (touch_options_t){.invert_x = true,
                             .x_min = CAL_X_MIN,
                             .x_max = CAL_X_MAX,
                             .y_min = CAL_Y_MIN,
                             .y_max = CAL_Y_MAX};
    if (spec == NULL || *spec == '\0') {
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
        int a, b, c, d;
        char tail;
        if (strcmp(tok, "swap") == 0) {
            out->swap_xy = !out->swap_xy;
        } else if (strcmp(tok, "invx") == 0) {
            out->invert_x = !out->invert_x;
        } else if (strcmp(tok, "invy") == 0) {
            out->invert_y = !out->invert_y;
        } else if (strcmp(tok, "debug") == 0) {
            out->debug = true;
        } else if (sscanf(tok, "cal=%d:%d:%d:%d%c", &a, &b, &c, &d, &tail) == 4 && a < b &&
                   c < d) {
            out->x_min = a;
            out->x_max = b;
            out->y_min = c;
            out->y_max = d;
        } else {
            return -EINVAL;
        }
    }
    return 0;
}

void touch_state_reset(touch_state_t *s)
{
    *s = (touch_state_t){0};
}

void touch_state_abs_x(touch_state_t *s, int value)
{
    s->pending_x = value;
}

void touch_state_abs_y(touch_state_t *s, int value)
{
    s->pending_y = value;
}

void touch_state_button(touch_state_t *s, bool down)
{
    s->pending_down = down;
}

static int trimmed_mean(const int *v, int n)
{
    long sum = 0;
    int lo = v[0], hi = v[0];
    for (int i = 0; i < n; i++) {
        sum += v[i];
        lo = v[i] < lo ? v[i] : lo;
        hi = v[i] > hi ? v[i] : hi;
    }
    return n <= 2 ? (int)(sum / n) : (int)((sum - lo - hi) / (n - 2));
}

bool touch_state_sync(touch_state_t *s)
{
    if (!s->pending_down) {
        s->down = false;
        s->sample_count = 0;
        return false;
    }
    bool started = !s->down;
    int slot = s->sample_count % TOUCH_SMOOTH;
    s->samples_x[slot] = s->pending_x;
    s->samples_y[slot] = s->pending_y;
    s->sample_count++;
    int n = s->sample_count < TOUCH_SMOOTH ? s->sample_count : TOUCH_SMOOTH;
    s->raw_x = trimmed_mean(s->samples_x, n);
    s->raw_y = trimmed_mean(s->samples_y, n);
    s->has_point = true;
    s->down = true;
    if (started) {
        s->tap_unreported = true;
    }
    return started;
}

bool touch_state_take_pressed(touch_state_t *s)
{
    bool pressed = s->down || s->tap_unreported;
    s->tap_unreported = false;
    return pressed;
}

static int32_t scale(int raw, int lo, int hi, int32_t size, bool invert)
{
    int v = raw < lo ? lo : raw > hi ? hi : raw;
    int32_t p = (int32_t)((long)(v - lo) * (size - 1) / (hi - lo));
    return invert ? size - 1 - p : p;
}

touch_point_t touch_map(const touch_options_t *o, int raw_x, int raw_y, int32_t w, int32_t h)
{
    int rx = o->swap_xy ? raw_y : raw_x;
    int ry = o->swap_xy ? raw_x : raw_y;
    return (touch_point_t){
        .x = scale(rx, o->x_min, o->x_max, w, o->invert_x),
        .y = scale(ry, o->y_min, o->y_max, h, o->invert_y),
    };
}

// Calibration is in the 90 degree frame and LVGL turns native points to the current rotation.
touch_point_t touch_native(const touch_options_t *o, int raw_x, int raw_y, int32_t w, int32_t h)
{
    return touch_to_native(TOUCH_ROT_90, w, h, touch_map(o, raw_x, raw_y, w, h));
}

touch_point_t touch_to_native(touch_rotation_t r, int32_t w, int32_t h, touch_point_t p)
{
    switch (r) {
    case TOUCH_ROT_90:
        return (touch_point_t){.x = p.y, .y = w - 1 - p.x};
    case TOUCH_ROT_180:
        return (touch_point_t){.x = w - 1 - p.x, .y = h - 1 - p.y};
    case TOUCH_ROT_270:
        return (touch_point_t){.x = h - 1 - p.y, .y = p.x};
    default:
        return p;
    }
}
