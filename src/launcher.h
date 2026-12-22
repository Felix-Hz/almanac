#ifndef ALMANAC_LAUNCHER_H
#define ALMANAC_LAUNCHER_H

#include "icon.h"
#include "lvgl.h"

#include <stddef.h>

enum { LAUNCHER_COLS = 4, LAUNCHER_ROWS = 2, LAUNCHER_PER_SCREEN = LAUNCHER_COLS * LAUNCHER_ROWS };

typedef struct {
    const char *name;
    const icon_t *icon;
} launcher_entry_t;

typedef void (*launcher_open_t)(size_t index);

lv_obj_t *launcher_create(lv_obj_t *parent, const launcher_entry_t *entries, size_t count,
                          launcher_open_t open);
size_t launcher_screen(lv_obj_t *launcher);

#endif
