#include "launcher.h"

#include "theme.h"

enum { TILE_ICON_SCALE = 2, TILE_BOX = 56, DOT = 6, DOTS_HEIGHT = 14, SCREENS_MAX = 8 };

typedef struct {
    lv_obj_t *pager;
    lv_obj_t *dots[SCREENS_MAX];
    size_t screens;
    launcher_open_t open;
} launcher_t;

static void tile_clicked(lv_event_t *e)
{
    lv_obj_t *tile = lv_event_get_current_target_obj(e);
    launcher_t *l = lv_event_get_user_data(e);
    l->open((size_t)(uintptr_t)lv_obj_get_user_data(tile));
}

size_t launcher_screen(lv_obj_t *launcher)
{
    launcher_t *l = lv_obj_get_user_data(launcher);
    int32_t w = lv_obj_get_width(l->pager);
    if (w <= 0) {
        return 0;
    }
    int32_t i = (lv_obj_get_scroll_x(l->pager) + w / 2) / w;
    return i < 0 ? 0 : (size_t)i >= l->screens ? l->screens - 1 : (size_t)i;
}

static void mark_dots(lv_obj_t *launcher)
{
    launcher_t *l = lv_obj_get_user_data(launcher);
    size_t at = launcher_screen(launcher);
    for (size_t i = 0; i < l->screens; i++) {
        lv_obj_set_style_bg_color(
            l->dots[i], i == at ? theme_palette()->accent : theme_palette()->rule, 0);
    }
}

static void pager_scrolled(lv_event_t *e)
{
    mark_dots(lv_event_get_user_data(e));
}

static void launcher_deleted(lv_event_t *e)
{
    lv_free(lv_event_get_user_data(e));
}

static void add_tile(lv_obj_t *screen, launcher_t *l, const launcher_entry_t *entry, size_t index)
{
    lv_obj_t *tile = theme_box(screen);
    lv_obj_set_clickable(tile, true);
    lv_obj_add_style(tile, &theme_styles()->pressed, LV_STATE_PRESSED);
    lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(tile, 8, 0);
    lv_obj_set_style_radius(tile, 6, 0);
    lv_obj_set_user_data(tile, (void *)(uintptr_t)index);
    lv_obj_add_event_cb(tile, tile_clicked, LV_EVENT_CLICKED, l);

    lv_obj_t *box = theme_box(tile);
    lv_obj_set_size(box, TILE_BOX, TILE_BOX);
    lv_obj_set_style_radius(box, 12, 0);
    lv_obj_set_style_bg_color(box, theme_palette()->surface, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(box, theme_palette()->rule, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_text_color(box, theme_palette()->accent, 0);
    lv_obj_t *icon = icon_create_scaled(box, entry->icon, TILE_ICON_SCALE);
    lv_obj_center(icon);

    theme_text(tile, TEXT_TAB, entry->name);
}

lv_obj_t *launcher_create(lv_obj_t *parent, const launcher_entry_t *entries, size_t count,
                          launcher_open_t open)
{
    launcher_t *l = lv_zalloc(sizeof *l);
    l->open = open;
    l->screens = (count + LAUNCHER_PER_SCREEN - 1) / LAUNCHER_PER_SCREEN;
    l->screens = l->screens == 0 ? 1 : l->screens > SCREENS_MAX ? SCREENS_MAX : l->screens;

    lv_obj_t *root = theme_box(parent);
    lv_obj_set_width(root, lv_pct(100));
    lv_obj_set_flex_grow(root, 1);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_user_data(root, l);
    lv_obj_add_event_cb(root, launcher_deleted, LV_EVENT_DELETE, l);

    l->pager = theme_box(root);
    lv_obj_set_width(l->pager, lv_pct(100));
    lv_obj_set_flex_grow(l->pager, 1);
    lv_obj_set_flex_flow(l->pager, LV_FLEX_FLOW_ROW);
    lv_obj_set_scrollable(l->pager, true);
    lv_obj_set_clickable(l->pager, true);
    lv_obj_set_scroll_dir(l->pager, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(l->pager, LV_SCROLL_SNAP_START);
    lv_obj_set_scroll_one(l->pager, true);
    lv_obj_set_scrollbar_mode(l->pager, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(l->pager, pager_scrolled, LV_EVENT_SCROLL_END, root);

    static const int32_t cols[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
                                   LV_GRID_TEMPLATE_LAST};
    static const int32_t rows[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    for (size_t s = 0; s < l->screens; s++) {
        lv_obj_t *screen = theme_box(l->pager);
        lv_obj_set_size(screen, lv_pct(100), lv_pct(100));
        lv_obj_set_style_grid_column_dsc_array(screen, cols, 0);
        lv_obj_set_style_grid_row_dsc_array(screen, rows, 0);
        lv_obj_set_layout(screen, LV_LAYOUT_GRID);
        lv_obj_set_style_pad_gap(screen, 6, 0);
        for (size_t i = s * LAUNCHER_PER_SCREEN; i < count && i < (s + 1) * LAUNCHER_PER_SCREEN;
             i++) {
            add_tile(screen, l, &entries[i], i);
            size_t slot = i % LAUNCHER_PER_SCREEN;
            lv_obj_t *tile = lv_obj_get_child(screen, -1);
            lv_obj_set_grid_cell(tile, LV_GRID_ALIGN_STRETCH, (int32_t)(slot % LAUNCHER_COLS), 1,
                                 LV_GRID_ALIGN_STRETCH, (int32_t)(slot / LAUNCHER_COLS), 1);
        }
    }

    lv_obj_t *dots = theme_box(root);
    lv_obj_set_size(dots, lv_pct(100), DOTS_HEIGHT);
    lv_obj_set_flex_flow(dots, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(dots, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(dots, 6, 0);
    lv_obj_set_hidden(dots, l->screens < 2);
    for (size_t i = 0; i < l->screens; i++) {
        l->dots[i] = theme_box(dots);
        lv_obj_set_size(l->dots[i], DOT, DOT);
        lv_obj_set_style_radius(l->dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(l->dots[i], LV_OPA_COVER, 0);
    }
    mark_dots(root);
    return root;
}
