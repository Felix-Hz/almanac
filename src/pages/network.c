#include "modal.h"
#include "page.h"
#include "source.h"
#include "theme.h"
#include "widgets.h"

#include <stdio.h>

static struct {
    lv_obj_t *headline, *note, *signal, *devices, *errors, *throughput;
} ui;

static union {
    device_t devices[DEVICES_MAX];
    router_error_t errors[ROUTER_ERRORS_MAX];
} lists;

static void open_devices(void)
{
    static const modal_spec_t spec = {
        .title = "Devices connected",
        .columns = 4,
        .headers = {"Device", "Band", "Signal", "Address"},
        .weights = {5, 2, 3, 3},
        .empty = "No device list from the router yet.",
    };
    int n = source_devices(lists.devices, DEVICES_MAX);
    n = n < 0 ? 0 : n;
    lv_obj_t *body = modal_open(&spec, n);
    for (int i = 0; i < n; i++) {
        const device_t *d = &lists.devices[i];
        char signal[24];
        snprintf(signal, sizeof signal, "%s %d", network_signal_word(d->signal_dbm), d->signal_dbm);
        const char *cells[] = {d->name, d->band, signal, d->ip};
        modal_add_row(body, &spec, cells);
    }
}

static void open_errors(void)
{
    static const modal_spec_t spec = {
        .title = "Router errors",
        .columns = 2,
        .headers = {"Time", "Message"},
        .weights = {1, 7},
        .empty = "No errors in the router's log.",
    };
    int n = source_router_errors(lists.errors, ROUTER_ERRORS_MAX);
    n = n < 0 ? 0 : n;
    lv_obj_t *body = modal_open(&spec, n);
    for (int i = 0; i < n; i++) {
        const char *cells[] = {lists.errors[i].time, lists.errors[i].text};
        modal_add_row(body, &spec, cells);
    }
}

static void network_update(void)
{
    network_input_t in;
    if (source_network(&in) != 0) {
        return;
    }
    network_view_t v;
    network_format(&in, &v);
    lv_label_set_text(ui.headline, v.headline);
    theme_text_alert(ui.headline, TEXT_HEADLINE, v.offline);
    lv_label_set_text(ui.note, v.note);
    lv_label_set_text(ui.signal, v.signal);
    lv_label_set_text(ui.devices, v.devices);
    lv_label_set_text(ui.errors, v.errors);
    theme_text_alert(ui.errors, TEXT_VALUE, v.errors_alert);
    lv_label_set_text(ui.throughput, v.throughput);
}

static void network_build(lv_obj_t *page)
{
    lv_obj_t *header = widget_page_header(page, 3, "Network", NULL);
    widget_live_badge(header, "Live \xc2\xb7 every 5 s");

    ui.headline = theme_text(page, TEXT_HEADLINE, "");
    lv_obj_set_style_margin_top(ui.headline, 8, 0);
    ui.note = widget_note(page);
    widget_spacer(page);

    lv_obj_t *list = widget_list(page);
    ui.signal = widget_list_row(list, "Signal", NULL);
    ui.devices = widget_list_row(list, "Devices", open_devices);
    ui.errors = widget_list_row(list, "Router errors", open_errors);
    ui.throughput = widget_list_row(list, "Throughput", NULL);

    network_update();
}

static const page_detail_t details[] = {{"devices", open_devices}, {"errors", open_errors}};

const page_t page_network = {
    .key = "network",
    .name = "Network",
    .icon = &ICON_NETWORK,
    .build = network_build,
    .update = network_update,
    .update_ms = 5000,
    .details = details,
    .details_count = sizeof details / sizeof details[0],
};
