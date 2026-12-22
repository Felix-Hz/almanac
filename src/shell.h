#ifndef ALMANAC_SHELL_H
#define ALMANAC_SHELL_H

#include "lvgl.h"

#include <stdbool.h>
#include <stddef.h>

enum { SHELL_ROTATE_MS = 30000 };

void shell_create(lv_obj_t *screen);
void shell_show(size_t index);
size_t shell_current(void);
bool shell_is_off(void);

#endif
