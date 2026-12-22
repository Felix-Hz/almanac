#ifndef ALMANAC_SHELL_H
#define ALMANAC_SHELL_H

#include "lvgl.h"

#include <stddef.h>

enum { SHELL_ROTATE_MS = 30000 };

void shell_create(lv_obj_t *screen);
void shell_show(size_t index);

#endif
