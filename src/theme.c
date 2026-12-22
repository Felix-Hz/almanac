#include "theme.h"

#include "fonts/fonts.h"

#include <ctype.h>

static theme_palette_t palette;
static theme_styles_t styles;

static void palette_init(void)
{
    palette = (theme_palette_t){
        .ground = lv_color_hex(0x081019),
        .surface = lv_color_hex(0x101829),
        .tint = lv_color_hex(0x10283a),
        .ink = lv_color_hex(0xefe7de),
        .ink2 = lv_color_hex(0xbdb6ad),
        .ink3 = lv_color_hex(0x8c8e84),
        .accent = lv_color_hex(0x63ceb5),
        .ember = lv_color_hex(0xef753a),
        .rule = lv_color_hex(0x213142),
    };
}

static void text_style(theme_text_t kind, const lv_font_t *font, lv_color_t color)
{
    lv_style_t *s = &styles.text[kind];
    lv_style_init(s);
    lv_style_set_text_font(s, font);
    lv_style_set_text_color(s, color);
}

static void styles_init(void)
{
    lv_style_init(&styles.screen);
    lv_style_set_bg_color(&styles.screen, palette.ground);
    lv_style_set_bg_opa(&styles.screen, LV_OPA_COVER);
    lv_style_set_text_color(&styles.screen, palette.ink);

    lv_style_init(&styles.box);
    lv_style_set_pad_all(&styles.box, 0);
    lv_style_set_pad_gap(&styles.box, 0);

    lv_style_init(&styles.rule_top);
    lv_style_set_border_side(&styles.rule_top, LV_BORDER_SIDE_TOP);
    lv_style_set_border_width(&styles.rule_top, 1);
    lv_style_set_border_color(&styles.rule_top, palette.rule);

    lv_style_init(&styles.rule_bottom);
    lv_style_set_border_side(&styles.rule_bottom, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_border_width(&styles.rule_bottom, 1);
    lv_style_set_border_color(&styles.rule_bottom, palette.rule);

    lv_style_init(&styles.pressed);
    lv_style_set_bg_color(&styles.pressed, palette.tint);
    lv_style_set_bg_opa(&styles.pressed, LV_OPA_COVER);

    lv_style_init(&styles.scrollbar);
    lv_style_set_width(&styles.scrollbar, 3);
    lv_style_set_pad_right(&styles.scrollbar, 0);
    lv_style_set_bg_color(&styles.scrollbar, palette.ink3);
    lv_style_set_bg_opa(&styles.scrollbar, LV_OPA_COVER);

    lv_style_init(&styles.nav);
    lv_style_set_bg_color(&styles.nav, palette.surface);
    lv_style_set_bg_opa(&styles.nav, LV_OPA_COVER);

    lv_style_init(&styles.tab);
    lv_style_set_text_color(&styles.tab, palette.ink3);
    lv_style_set_pad_top(&styles.tab, 8);
    lv_style_set_pad_row(&styles.tab, 4);

    lv_style_init(&styles.tab_checked);
    lv_style_set_bg_color(&styles.tab_checked, palette.tint);
    lv_style_set_bg_opa(&styles.tab_checked, LV_OPA_COVER);
    lv_style_set_text_color(&styles.tab_checked, palette.accent);
    lv_style_set_border_side(&styles.tab_checked, LV_BORDER_SIDE_TOP);
    lv_style_set_border_width(&styles.tab_checked, 2);
    lv_style_set_border_color(&styles.tab_checked, palette.accent);

    text_style(TEXT_EYEBROW, &font_mono_10, palette.ink3);
    text_style(TEXT_BODY, &font_sans_13, palette.ink2);
    text_style(TEXT_VALUE, &font_sans_14, palette.ink);
    text_style(TEXT_FIGURE, &font_sans_28, palette.ink);
    text_style(TEXT_TITLE, &font_serif_22, palette.ink2);
    text_style(TEXT_HEADLINE, &font_serif_40, palette.ink);
    text_style(TEXT_DISPLAY, &font_display_112, palette.ink);
    text_style(TEXT_LINK, &font_sans_14, palette.ink3);
    lv_style_init(&styles.text[TEXT_TAB]);
    lv_style_set_text_font(&styles.text[TEXT_TAB], &font_mono_10);
    lv_style_set_text_letter_space(&styles.text[TEXT_DISPLAY], -4);
    lv_style_set_text_letter_space(&styles.text[TEXT_HEADLINE], -1);
}

void theme_init(void)
{
    palette_init();
    styles_init();
}

const theme_palette_t *theme_palette(void)
{
    return &palette;
}

const theme_styles_t *theme_styles(void)
{
    return &styles;
}

lv_obj_t *theme_box(lv_obj_t *parent)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_add_style(box, &styles.box, 0);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_clickable(box, false);
    return box;
}

void theme_text_set(lv_obj_t *label, theme_text_t kind, const char *text)
{
    if (kind != TEXT_EYEBROW && kind != TEXT_TAB) {
        lv_label_set_text(label, text);
        return;
    }
    char caps[64];
    size_t i = 0;
    for (; text[i] != '\0' && i < sizeof caps - 1; i++) {
        caps[i] = (char)toupper((unsigned char)text[i]);
    }
    caps[i] = '\0';
    lv_label_set_text(label, caps);
}

void theme_text_alert(lv_obj_t *label, theme_text_t kind, bool alert)
{
    if (alert) {
        lv_obj_set_style_text_color(label, palette.ember, 0);
    } else {
        lv_obj_remove_local_style_prop(label, LV_STYLE_TEXT_COLOR, 0);
    }
    (void)kind;
}

lv_obj_t *theme_text(lv_obj_t *parent, theme_text_t kind, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_add_style(label, &styles.text[kind], 0);
    theme_text_set(label, kind, text);
    return label;
}
