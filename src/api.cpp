//
// Created by willbz on 12/7/26.
//

#include "dux/dux.h"

#include "core/diagnostic.hpp"
#include "core/parser.hpp"
#include "core/vm.hpp"

extern "C" {

dux_config dux_default_config(void) {
    return dux_config{
        .max_source_bytes = 64 * 1024,
        .max_instructions = 4096,
        .max_text_bytes = 1024
    };
}

dux_vm *dux_create(const dux_host *host, const dux_config *config) {
    if (host == nullptr ||
        host->write_text == nullptr ||
        host->tap_enter == nullptr
    ) {
        return nullptr;
    }

    const auto selected = config != nullptr
        ? *config
        : dux_default_config();

    if (selected.max_source_bytes > std::numeric_limits<std::uint32_t>::max() - 1ULL) {
        return nullptr;
    }

    try {
        auto *vm = new dux_vm;
        vm->host = *host;
        vm->config = selected;
        return vm;
    } catch (...) {
        return nullptr;
    }
}

void dux_destroy(const dux_vm *vm) {
    delete vm;
}

dux_status dux_load(dux_vm *vm, const char *source, size_t length) {
    if (vm == nullptr) {
        return DUX_STATUS_ERROR;
    }

    dux::detail::reset(*vm);

    if (source == nullptr && length != 0) {
        return dux::detail::fail(*vm, "Source pointer is null");
    }

    if (length > vm->config.max_source_bytes) {
        return dux::detail::fail(*vm, "Source limit exceeded");
    }

    try {
        if (length != 0) {
            vm->source.assign(source, length);
        }

        if (vm->source.find('\0') != std::string::npos) {
            return dux::detail::fail(*vm, "Embedded null bytes are not supported");
        }

        return dux::detail::parse(*vm);
    } catch (const std::bad_alloc &) {
        return dux::detail::fail(*vm, "Allocation failed");
    } catch (...) {
        return dux::detail::fail(*vm, "Unexpected load failure");
    }
}

dux_status dux_step(dux_vm *vm, uint64_t now_ms, uint32_t budget) {
    if (vm == nullptr) {
        return DUX_STATUS_ERROR;
    }

    try {
        return dux::detail::execute(*vm, now_ms, budget);
    } catch (...) {
        return dux::detail::fail(*vm, "Unexpected execution failure");
    }
}

void dux_cancel(dux_vm *vm) {
    if (vm != nullptr && (vm->status == DUX_STATUS_READY || vm->status == DUX_STATUS_WAITING)) {
        vm->status = DUX_STATUS_CANCELLED;
        vm->delay_active = false;
    }
}

dux_status dux_get_status(const dux_vm *vm) {
    return vm != nullptr ? vm->status : DUX_STATUS_ERROR;
}

dux_error dux_get_error(const dux_vm *vm) {
    if (vm == nullptr) {
        return dux_error{
            .message = "Invalid VM",
            .line = 0,
            .column = 0
        };
    }

    return dux_error{
        .message = vm->error_message,
        .line = vm->error_line,
        .column = vm->error_column
    };
}

}