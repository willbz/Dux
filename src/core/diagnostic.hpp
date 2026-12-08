//
// Created by willbz on 12/7/26.
//

#ifndef DUX_DIAGNOSTIC_HPP
#define DUX_DIAGNOSTIC_HPP

#include "vm.hpp"

#include <cstdint>

namespace dux::detail {

    inline void clear_error(dux_vm& vm) noexcept {
        vm.error_message = "";
        vm.error_line = 0;
        vm.error_column = 0;
    }

    inline dux_status fail(
        dux_vm& vm,
        const char* message,
        std::uint32_t line = 0,
        std::uint32_t column = 0
    ) {
        vm.error_message = message;
        vm.error_line = line;
        vm.error_column = column;
        vm.status = DUX_STATUS_ERROR;
        return vm.status;
    }

}

#endif //DUX_DIAGNOSTIC_HPP
