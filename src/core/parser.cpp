//
// Created by willbz on 12/7/26.
//

#include "parser.hpp"

#include <charconv>
#include <cstdint>
#include <string_view>
#include <system_error>

#include "diagnostic.hpp"
#include "instruction.hpp"

namespace {
    bool is_space(const char value) noexcept {
        return value == ' ' || value == '\t';
    }

    std::string_view trim(std::string_view text) noexcept {
        while (!text.empty() && is_space(text.front())) {
            text.remove_prefix(1);
        }

        while (!text.empty() && is_space(text.back())) {
            text.remove_suffix(1);
        }

        return text;
    }
}

namespace dux::detail {

    static bool parse_line(
        dux_vm& vm,
        const std::string_view line,
        const std::size_t source_offset,
        const std::uint32_t line_number
    ) {
        std::size_t start = 0;
        while (start < line.size() && is_space(line[start])) {
            ++start;
        }

        if (start == line.size()) {
            return true;
        }

        std::size_t end = start;
        while (end < line.size() && !is_space(line[end])) {
            ++end;
        }

        const auto command = line.substr(start, end - start);
        const auto column = static_cast<std::uint32_t>(start + 1);

        if (command == "REM") {
            return true;
        }

        Instruction instruction{};
        instruction.line = line_number;
        instruction.column = column;

        if (command == "STRING") {
            instruction.opcode = Opcode::WriteText;

            const auto text_start = end < line.size() ? end + 1 : end;
            instruction.offset = source_offset + text_start;
            instruction.length = line.size() - text_start;

            if (instruction.length > vm.config.max_text_bytes) {
                fail(vm, "STRING exceeds text limit", line_number,  column);
                return false;
            }
        } else if (command == "ENTER") {
            instruction.opcode = Opcode::TapEnter;

            if (!trim(line.substr(end)).empty()) {
                fail(vm, "ENTER does not accept arguments", line_number, column);
                return false;
            }
        } else if (command == "DELAY") {
            instruction.opcode = Opcode::Delay;

            const auto argument = trim(line.substr(end));
            if (argument.empty()) {
                fail(vm,"DELAY requires milliseconds", line_number, column);
                return false;
            }

            const auto [ptr, ec] = std::from_chars(
                argument.data(),
                argument.data() + argument.size(),
                instruction.duration_ms
            );

            if (ec != std::errc{} || ptr != argument.data() + argument.size()) {
                fail(vm, "Invalid DELAY value", line_number, column);
                return false;
            }
        } else {
            fail(vm, "Unknown command", line_number, column);
            return false;
        }

        if (vm.instructions.size() >= vm.config.max_instructions) {
            fail(vm, "Instruction limit exceeded", line_number, column);
            return false;
        }

        vm.instructions.push_back(instruction);
        return true;
    }

    // TODO: Allow parsing independently of running VM
    dux_status parse(dux_vm& vm) {
        const std::string_view source(vm.source);
        std::size_t offset = 0;
        std::uint32_t line_number = 1;

        while (offset < source.size()) {
            const auto newline = source.find('\n', offset);
            const auto end = newline == std::string_view::npos
                ? source.size()
                : newline;

            auto line = source.substr(offset, end - offset);

            if (!line.empty() && line.back() == '\r') {
                line.remove_suffix(1);
            }

            if (!parse_line(vm, line, offset, line_number)) {
                return vm.status;
            }

            if (newline == std::string_view::npos) {
                break;
            }

            offset = newline + 1;
            ++line_number;
        }

        vm.status = vm.instructions.empty()
            ? DUX_STATUS_FINISHED
            : DUX_STATUS_READY;

        return vm.status;
    }

}
