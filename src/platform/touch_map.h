#ifndef ALMANAC_TOUCH_MAP_H
#define ALMANAC_TOUCH_MAP_H

#include <stdbool.h>
#include <stdint.h>

enum { TOUCH_SMOOTH = 4 };

typedef enum { TOUCH_ROT_0, TOUCH_ROT_90, TOUCH_ROT_180, TOUCH_ROT_270 } touch_rotation_t;

typedef struct {
    bool swap_xy, invert_x, invert_y, debug;
    int x_min, x_max, y_min, y_max;
} touch_options_t;

typedef struct {
    int32_t x, y;
} touch_point_t;

typedef struct {
    int pending_x, pending_y;
    bool pending_down;
    int samples_x[TOUCH_SMOOTH], samples_y[TOUCH_SMOOTH];
    int sample_count;
    int raw_x, raw_y;
    bool down;
    bool tap_unreported;
    bool has_point;
} touch_state_t;

int touch_options_parse(const char *spec, touch_options_t *out);

void touch_state_reset(touch_state_t *s);
void touch_state_abs_x(touch_state_t *s, int value);
void touch_state_abs_y(touch_state_t *s, int value);
void touch_state_button(touch_state_t *s, bool down);
bool touch_state_sync(touch_state_t *s);
bool touch_state_take_pressed(touch_state_t *s);

touch_point_t touch_map(const touch_options_t *o, int raw_x, int raw_y, int32_t w, int32_t h);
touch_point_t touch_to_native(touch_rotation_t r, int32_t w, int32_t h, touch_point_t p);
touch_point_t touch_native(const touch_options_t *o, int raw_x, int raw_y, int32_t w, int32_t h);

#endif
