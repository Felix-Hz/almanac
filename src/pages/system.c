#include "page.h"
#include "widgets.h"

static void system_build(lv_obj_t *page)
{
    widget_page_header(page, 2, "System", "");
}

const page_t page_system = {
    .name = "System",
    .icon = &ICON_SYSTEM,
    .build = system_build,
};
