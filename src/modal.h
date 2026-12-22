#ifndef ALMANAC_MODAL_H
#define ALMANAC_MODAL_H

#include "lvgl.h"

#include <stdbool.h>
#include <stdint.h>

enum { MODAL_COLUMNS_MAX = 5 };

typedef struct {
    const char *title;
    uint8_t columns;
    const char *headers[MODAL_COLUMNS_MAX];
    uint8_t weights[MODAL_COLUMNS_MAX];
    const char *empty;
    bool hide_count;
} modal_spec_t;

lv_obj_t *modal_open(const modal_spec_t *spec, int rows);
void modal_add_row(lv_obj_t *body, const modal_spec_t *spec, const char *const cells[]);
void modal_add_note(lv_obj_t *body, const char *text);
void modal_close(void);
bool modal_is_open(void);

#endif
