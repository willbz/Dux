//
// Created by willbz on 12/6/26.
//

#include <charconv>
#include <string>
#include <string_view>
#include <vector>
#include <cstdint>

#include "diagnostic.hpp"
#include "instruction.hpp"
#include "dux/dux.h"
#include "vm.hpp"

#include "parser.hpp"

namespace dux::detail {
    void reset(dux_vm& vm) noexcept {
        vm.instructions.clear();
        vm.source.clear();
        vm.pc = 0;
        vm.delay_active = false;
        vm.has_previous_time = false;
        vm.status = DUX_STATUS_FINISHED;
        clear_error(vm);
    }

    dux_status execute(dux_vm& vm, std::uint64_t now_ms, std::uint32_t budget) {
        if (vm.status != DUX_STATUS_READY && vm.status != DUX_STATUS_WAITING) {
            return vm.status;
        }

        if (budget == 0) {
            return vm.status;
        }

        if (vm.has_previous_time && now_ms < vm.previous_time_ms) {
            return fail(vm, "Clock moved backwards");
        }

        vm.has_previous_time = true;
        vm.previous_time_ms = now_ms;
        vm.status = DUX_STATUS_READY;

        while (budget > 0 && vm.pc < vm.instructions.size()) {
            --budget;
            const auto& instruction = vm.instructions[vm.pc];

            if (instruction.opcode == Opcode::Delay) {
                if (!vm.delay_active) {
                    vm.delay_active = true;
                    vm.delay_started_ms = now_ms;
                }

                if (now_ms - vm.delay_started_ms < instruction.duration_ms) {
                    vm.status = DUX_STATUS_WAITING;
                    return vm.status;
                }

                vm.delay_active = false;
                ++vm.pc;
                continue;
            }

            dux_host_result result = DUX_HOST_ERROR;

            if (instruction.opcode == Opcode::WriteText) {
                if (instruction.length == 0) {
                    ++vm.pc;
                    continue;
                }

                result = vm.host.write_text(
                    vm.host.user_data,
                    vm.source.data() + instruction.offset,
                    instruction.length
                );
            } else {
                result = vm.host.tap_enter(vm.host.user_data);
            }

            if (result == DUX_HOST_BUSY) {
                vm.status = DUX_STATUS_WAITING;
                return vm.status;
            }

            if (result != DUX_HOST_OK) {
                return fail(vm, "Host operation failed", instruction.line, instruction.column);
            }

            ++vm.pc;
        }

        vm.status = vm.pc == vm.instructions.size()
            ? DUX_STATUS_FINISHED
            : DUX_STATUS_READY;

        return vm.status;
    }
}