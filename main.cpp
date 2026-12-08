#include <chrono>
#include <cstdio>
#include <memory>
#include <thread>

#include "dux/dux.h"

namespace {

    dux_host_result write_text(void *, const char *text, const size_t length) {
        std::fputs("TEXT: ", stdout);
        std::fwrite(text, 1, length, stdout);
        std::fputc('\n', stdout);
        return DUX_HOST_OK;
    }

    dux_host_result tap_enter(void *) {
        std::puts("KEY: ENTER");
        return DUX_HOST_OK;
    }

}

int main() {
    constexpr dux_host host{
        .user_data = nullptr,
        .write_text = write_text,
        .tap_enter = tap_enter
    };

    const std::unique_ptr<dux_vm, decltype(&dux_destroy)> vm{
        dux_create(&host, nullptr),
        dux_destroy
    };

    if (!vm) {
        std::fputs("Could not create interpreter\n", stderr);
        return 1;
    }

    constexpr char source[] =
        "REM Desktop testing demonstration\n"
        "STRING Hello from Dux!\n"
        "DELAY 250\n"
        "ENTER\n";

    auto status = dux_load(vm.get(), source, sizeof(source) - 1);
    const auto start = std::chrono::steady_clock::now();

    while (status == DUX_STATUS_READY || status == DUX_STATUS_WAITING) {
        const auto elapsed = std::chrono::steady_clock::now() - start;

        const auto now_ms = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count()
        );

        status = dux_step(vm.get(), now_ms, 32);

        if (status == DUX_STATUS_WAITING) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    if (status == DUX_STATUS_ERROR) {
        const auto error = dux_get_error(vm.get());
        std::fprintf(
            stderr,
            "%u:%u: %s\n",
            static_cast<unsigned>(error.line),
            static_cast<unsigned>(error.column),
            error.message
        );
        return 1;
    }

    return 0;
}