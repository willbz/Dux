//
// Created by willbz on 12/7/26.
//

#ifndef DUX_INSTRUCTION_HPP
#define DUX_INSTRUCTION_HPP
#include <cstddef>
#include <cstdint>

namespace dux::detail {

    enum class Opcode {
        WriteText,
        TapEnter,
        Delay
    };

    struct Instruction {
        Opcode opcode{};
        std::uint32_t line{};
        std::uint32_t column{};
        std::size_t offset{};
        std::size_t length{};
        std::uint64_t duration_ms{};
    };
}

#endif // DUX_INSTRUCTION_HPP