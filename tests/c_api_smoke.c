//
// Created by willbz on 12/6/26.
//

#include <stddef.h>

#include "dux/dux.h"

static dux_host_result write_text(
    void *user,
    const char *text,
    size_t length
) {
    (void)user;
    (void)text;
    (void)length;
    return DUX_HOST_OK;
}

static dux_host_result tap_enter(void *user) {
    (void)user;
    return DUX_HOST_OK;
}

int main() {
    const dux_host host = {.user_data = NULL, .write_text = write_text, .tap_enter = tap_enter};
    dux_vm *vm = dux_create(&host, NULL);

    if (vm == NULL) {
        return 1;
    }

    const char source[] = "ENTER\n";
    const dux_status loaded = dux_load(vm, source, sizeof(source) - 1);
    const dux_status executed = dux_step(vm, 0, 1);

    dux_destroy(vm);

    return loaded == DUX_STATUS_READY && executed == DUX_STATUS_FINISHED ? 0 : 1;
}