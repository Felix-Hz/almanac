#ifndef ALMANAC_TOUCH_H
#define ALMANAC_TOUCH_H

#include "lvgl.h"

#include <stdbool.h>

typedef struct {
    bool swap_xy, invert_x, invert_y, debug;
    int x_min, x_max, y_min, y_max;
} touch_options_t;

int touch_options_parse(const char *spec, touch_options_t *out);
lv_indev_t *touch_create(const char *path, const touch_options_t *opts);

#endif
