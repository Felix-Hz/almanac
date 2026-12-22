#ifndef ALMANAC_ICON_H
#define ALMANAC_ICON_H

#include "lvgl.h"
#include <stdint.h>

enum { ICON_SIZE = 16 };

typedef struct {
    uint8_t x, y, w, h;
} icon_rect_t;

typedef struct {
    const icon_rect_t *rects;
    uint8_t count;
} icon_t;

#define ICON(...)                                                                                  \
    {                                                                                              \
        .rects = (const icon_rect_t[]){__VA_ARGS__},                                               \
        .count = sizeof((const icon_rect_t[]){__VA_ARGS__}) / sizeof(icon_rect_t),                 \
    }

extern const icon_t ICON_TODAY, ICON_SYSTEM, ICON_NETWORK, ICON_POWER;

lv_obj_t *icon_create(lv_obj_t *parent, const icon_t *icon);

#endif
