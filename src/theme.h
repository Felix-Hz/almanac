#ifndef ALMANAC_THEME_H
#define ALMANAC_THEME_H

#include "lvgl.h"

enum {
    THEME_WIDTH = 480,
    THEME_HEIGHT = 320,
    THEME_NAV_HEIGHT = 48,
    THEME_PAD_X = 18,
    THEME_PAD_TOP = 14,
    THEME_PAD_BOTTOM = 12,
    THEME_GAP = 12,
};

typedef struct {
    lv_color_t ground, surface, tint, ink, ink2, ink3, accent, ember, rule;
} theme_palette_t;

typedef enum {
    TEXT_EYEBROW,
    TEXT_BODY,
    TEXT_VALUE,
    TEXT_FIGURE,
    TEXT_TITLE,
    TEXT_HEADLINE,
    TEXT_DISPLAY,
    TEXT_LINK,
    TEXT_TAB,
    TEXT_KIND_COUNT,
} theme_text_t;

typedef struct {
    lv_style_t screen;
    lv_style_t box;
    lv_style_t rule_top;
    lv_style_t rule_bottom;
    lv_style_t pressed;
    lv_style_t scrollbar;
    lv_style_t nav;
    lv_style_t tab;
    lv_style_t tab_checked;
    lv_style_t text[TEXT_KIND_COUNT];
} theme_styles_t;

void theme_init(void);
const theme_palette_t *theme_palette(void);
const theme_styles_t *theme_styles(void);

lv_obj_t *theme_box(lv_obj_t *parent);
lv_obj_t *theme_text(lv_obj_t *parent, theme_text_t kind, const char *text);
void theme_text_set(lv_obj_t *label, theme_text_t kind, const char *text);
void theme_text_alert(lv_obj_t *label, theme_text_t kind, bool alert);

#endif
