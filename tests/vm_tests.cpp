//
// Created by willbz on 12/6/26.
//

#include <memory>
#include <string>
#include <vector>

#include "dux/dux.h"

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            std::fprintf(stderr, "Failed at line %d: %s\n",             \
                         __LINE__, #condition);                         \
            std::abort();                                               \
        }                                                               \
    } while (false)

namespace {
    struct RecordingHost {
        std::vector<std::string> events;
        bool busy{};
        bool fail{};
    };
}

static dux_host_result write_text(
    void *user,
    const char* text,
    size_t length
) noexcept {
    auto&[events, busy, fail] = *static_cast<RecordingHost *>(user);

    if (fail) {
        return DUX_HOST_ERROR;
    }
    if (busy) {
        return DUX_HOST_BUSY;
    }

    try {
        events.emplace_back(text, length);
        return DUX_HOST_OK;
    } catch (...) {
        return DUX_HOST_ERROR;
    }
}

dux_host_result tap_enter(void* user) noexcept {
    return write_text(user, "<ENTER>", 7);
}

int main() {
    RecordingHost recording;
    const dux_host host{
        .user_data = &recording,
        .write_text = write_text,
        .tap_enter = tap_enter
    };

    const std::unique_ptr<dux_vm, decltype(&dux_destroy)> vm{
        dux_create(&host, nullptr),
        dux_destroy
    };
    CHECK(vm != nullptr);

    const auto load = [&](std::string_view source) {
        recording.events.clear();
        return dux_load(vm.get(), source.data(), source.size());
    };

    CHECK(load(
    "REM Example\r\n"
        "STRING hello\r\n"
        "DELAY 100\r\n"
        "ENTER\r\n"
    ) == DUX_STATUS_READY);

    CHECK(recording.events.empty());
    CHECK(dux_step(vm.get(), 0, 32) == DUX_STATUS_WAITING);
    CHECK(recording.events.size() == 1);
    CHECK(recording.events[0] == "hello");
    CHECK(dux_step(vm.get(), 99, 32) == DUX_STATUS_WAITING);
    CHECK(recording.events.size() == 1);
    CHECK(dux_step(vm.get(), 100, 32) == DUX_STATUS_FINISHED);
    CHECK(recording.events.back() == "<ENTER>");

    // Parse failure must prevent all execution.
    CHECK(load("STRING never\nINVALID\n") == DUX_STATUS_ERROR);
    CHECK(dux_get_error(vm.get()).line == 2);
    CHECK(dux_step(vm.get(), 0, 32) == DUX_STATUS_ERROR);
    CHECK(recording.events.empty());

    // BUSY must retry without advancing or duplicating accepted work.
    CHECK(load("STRING retry\nENTER\n") == DUX_STATUS_READY);
    recording.busy = true;
    CHECK(dux_step(vm.get(), 0, 32) == DUX_STATUS_WAITING);
    CHECK(recording.events.empty());
    recording.busy = false;
    CHECK(dux_step(vm.get(), 1, 1) == DUX_STATUS_READY);
    CHECK(recording.events.size() == 1);
    CHECK(dux_step(vm.get(), 1, 1) == DUX_STATUS_FINISHED);
    CHECK(recording.events.size() == 2);

    CHECK(load("DELAY 100\nENTER\n") == DUX_STATUS_READY);
    CHECK(dux_step(vm.get(), 0, 32) == DUX_STATUS_WAITING);
    dux_cancel(vm.get());
    CHECK(dux_step(vm.get(), 100, 32) == DUX_STATUS_CANCELLED);
    CHECK(recording.events.empty());

    CHECK(load("ENTER\n") == DUX_STATUS_READY);
    recording.fail = true;
    CHECK(dux_step(vm.get(), 0, 1) == DUX_STATUS_ERROR);
    CHECK(dux_get_error(vm.get()).line == 1);
    recording.fail = false;

    CHECK(load("STRING  spaced \n") == DUX_STATUS_READY);
    CHECK(dux_step(vm.get(), 0, 1) == DUX_STATUS_FINISHED);
    CHECK(recording.events[0] == " spaced ");

    CHECK(load("DELAY -1\n") == DUX_STATUS_ERROR);
    CHECK(load("ENTER extra\n") == DUX_STATUS_ERROR);
    CHECK(load("") == DUX_STATUS_FINISHED);

    auto config = dux_default_config();
    config.max_instructions = 1;

    const std::unique_ptr<dux_vm, decltype(&dux_destroy)> limited{
        dux_create(&host, &config),
        dux_destroy
    };
    CHECK(limited != nullptr);

    constexpr char too_many[] = "ENTER\nENTER\n";
    CHECK(dux_load(
        limited.get(), too_many, sizeof(too_many) - 1
    ) == DUX_STATUS_ERROR);

    std::puts("All VM tests passed");
}