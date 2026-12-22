#ifndef ALMANAC_TOUCH_H
#define ALMANAC_TOUCH_H

#include "lvgl.h"
#include "platform/touch_map.h"

lv_indev_t *touch_create(const char *path, const touch_options_t *opts);

#endif
