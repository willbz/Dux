//
// Created by willbz on 12/7/26.
//

#ifndef DUX_VM_HPP
#define DUX_VM_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "instruction.hpp"
#include "dux/dux.h"


struct dux_vm {
    dux_host host{};
    dux_config config{};

    std::string source;
    std::vector<dux::detail::Instruction> instructions;
    std::size_t pc{};

    dux_status status{DUX_STATUS_FINISHED};

    const char* error_message{""};
    std::uint32_t error_line{};
    std::uint32_t error_column{};

    bool delay_active{};
    std::uint32_t delay_started_ms{};

    bool has_previous_time{};
    std::uint64_t previous_time_ms{};
};

namespace dux::detail {

    void reset(dux_vm& vm) noexcept;

    dux_status execute(dux_vm& vm, std::uint64_t now_ms, std::uint32_t budget);

}

#endif //DUX_VM_HPP
