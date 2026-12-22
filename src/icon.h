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

extern const icon_t ICON_TODAY, ICON_SYSTEM, ICON_NETWORK, ICON_POWER, ICON_ALL, ICON_SETTINGS;
extern const icon_t ICON_WX_CLEAR, ICON_WX_PARTLY, ICON_WX_CLOUD, ICON_WX_FOG, ICON_WX_RAIN,
    ICON_WX_SNOW, ICON_WX_STORM;

lv_obj_t *icon_create(lv_obj_t *parent, const icon_t *icon);
lv_obj_t *icon_create_scaled(lv_obj_t *parent, const icon_t *icon, int32_t scale);

#endif
