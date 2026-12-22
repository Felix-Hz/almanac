#ifndef ALMANAC_PAGE_H
#define ALMANAC_PAGE_H

#include "icon.h"
#include "lvgl.h"

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *name;
    void (*open)(void);
} page_detail_t;

typedef struct {
    const char *key;
    const char *name;
    const icon_t *icon;
    void (*build)(lv_obj_t *page);
    void (*update)(void);
    uint32_t update_ms;
    const page_detail_t *details;
    size_t details_count;
} page_t;

extern const page_t page_today, page_system, page_network, page_settings;

extern const page_t *const pages[];
extern const size_t pages_count;

#endif
