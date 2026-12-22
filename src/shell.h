#ifndef ALMANAC_SHELL_H
#define ALMANAC_SHELL_H

#include "data/settings.h"
#include "lvgl.h"

#include <stdbool.h>
#include <stddef.h>

#define SHELL_LAUNCHER ((size_t)-1)

enum { SHELL_IDLE_OFF_MS = 60000 };

typedef int (*shell_minute_fn)(void);

void shell_create(lv_obj_t *screen);
void shell_show(size_t index);
void shell_show_launcher(void);
size_t shell_current(void);
bool shell_is_off(void);

const settings_t *shell_settings(void);
int shell_apply_settings(const settings_t *s);
void shell_set_minute_source(shell_minute_fn fn);

#endif
