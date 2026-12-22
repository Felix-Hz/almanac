#include "page.h"
#include "widgets.h"

static void network_build(lv_obj_t *page)
{
    widget_page_header(page, 3, "Network", "");
}

const page_t page_network = {
    .name = "Network",
    .icon = &ICON_NETWORK,
    .build = network_build,
};
