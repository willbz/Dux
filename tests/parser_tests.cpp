//
// Created by willbz on 12/8/26.
//

#include "core/instruction.hpp"
#include "core/parser.hpp"
#include "core/vm.hpp"

namespace {

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            std::fprintf(stderr, "Failed at line %d: %s\n",             \
                         __LINE__, #condition);                         \
            std::abort();                                               \
        }                                                               \
    } while (false)

    struct ParserFixture {
        dux_vm vm{};

        ParserFixture() {
            vm.config = dux_default_config();
        }

        dux_status parse(const std::string_view source) {
            // internal parser expects a reset vm
            dux::detail::reset(vm);
            vm.source = std::string(source);
            return dux::detail::parse(vm);
        }

        [[nodiscard]] std::string_view text(const std::size_t index) const {
            const auto& instruction = vm.instructions.at(index);

            return std::string_view(vm.source).substr(
                instruction.offset,
                instruction.length
            );
        }
    };

    void test_empty_and_comment_only_sources() {
        ParserFixture fixture;

        constexpr std::string_view sources[] = {
            "",
            "\n",
            " \t\n\r\n",
            "REM",
            "REM comment\n",
            " \tREM ignored command: INVALID\r\n\n"
        };

        for (const auto source: sources) {
            CHECK(fixture.parse(source) == DUX_STATUS_FINISHED);
            CHECK(fixture.vm.instructions.empty());
            CHECK(fixture.vm.error_line == 0);
            CHECK(fixture.vm.error_column == 0);
        }
    }

    void test_basic_instructions() {
        ParserFixture fixture;

        CHECK(fixture.parse(
            "REM comment\n"
            "STRING hello\n"
            "DELAY 250\n"
            "ENTER\n"
        ) == DUX_STATUS_READY);

        const auto& instructions = fixture.vm.instructions;
        CHECK(instructions.size() == 3);

        CHECK(instructions[0].opcode == dux::detail::Opcode::WriteText);
        CHECK(instructions[0].line == 2);
        CHECK(instructions[0].column == 1);
        CHECK(fixture.text(0) == "hello");

        CHECK(instructions[1].opcode == dux::detail::Opcode::Delay);
        CHECK(instructions[1].duration_ms == 250);
        CHECK(instructions[1].line == 3);

        CHECK(instructions[2].opcode == dux::detail::Opcode::TapEnter);
        CHECK(instructions[2].line == 4);

        CHECK(fixture.vm.pc == 0);
        CHECK(!fixture.vm.delay_active);
        CHECK(!fixture.vm.has_previous_time);
    }

    void test_crlf_indentation_and_no_final_newline() {
        ParserFixture fixture;

        CHECK(fixture.parse(
           "\r\n"
           " \tSTRING hello\r\n"
           "\tDELAY\t42 \t\r\n"
           "  ENTER \t"
        ) == DUX_STATUS_READY);

        const auto& instructions = fixture.vm.instructions;
        CHECK(instructions.size() == 3);

        CHECK(instructions[0].line == 2);
        CHECK(instructions[0].column == 3);
        CHECK(fixture.text(0) == "hello");

        CHECK(instructions[1].line == 3);
        CHECK(instructions[1].column == 2);
        CHECK(instructions[1].duration_ms == 42);

        CHECK(instructions[2].line == 4);
        CHECK(instructions[2].column == 3);
    }

    void test_string_preserves_literal_text() {
        ParserFixture fixture;

        CHECK(fixture.parse(
            "STRING  leading and trailing \t\n"
            "STRING\t\ttext\n"
            "STRING REM is literal text\n"
            "STRING\n"
            "STRING "
        ) == DUX_STATUS_READY);

        CHECK(fixture.vm.instructions.size() == 5);

        CHECK(fixture.text(0) == " leading and trailing \t");
        CHECK(fixture.text(1) == "\ttext");
        CHECK(fixture.text(2) == "REM is literal text");
        CHECK(fixture.text(3).empty());
        CHECK(fixture.text(4).empty());
    }

    void test_delay_boundaries() {
        ParserFixture fixture;

        CHECK(fixture.parse(
            "DELAY 0\n"
            "DELAY 18446744073709551615"
        ) == DUX_STATUS_READY);

        CHECK(fixture.vm.instructions.size() == 2);
        CHECK(fixture.vm.instructions[0].duration_ms == 0);
        CHECK(fixture.vm.instructions[1].duration_ms == std::numeric_limits<std::uint64_t>::max());
    }

    void test_invalid_delay_arguments() {
        ParserFixture fixture;

        constexpr std::string_view sources[] = {
            "DELAY",
            "DELAY \t",
            "DELAY -1",
            "DELAY +1",
            "DELAY 1.5",
            "DELAY abc",
            "DELAY 12ms",
            "DELAY 1 2",
            "DELAY 18446744073709551616",
        };

        for (const auto source : sources) {
            CHECK(fixture.parse(source) == DUX_STATUS_ERROR);
            CHECK(fixture.vm.instructions.empty());
            CHECK(fixture.vm.error_line == 1);
            CHECK(fixture.vm.error_column == 1);
            CHECK(!std::string_view(fixture.vm.error_message).empty());
        }
    }

    void test_invalid_commands_and_arguments() {
        ParserFixture fixture;

        constexpr std::string_view sources[] = {
            "INVALID",
            "string hello",
            "REMARK not a comment",
            "ENTER extra",
            "ENTER ENTER"
        };

        for (const auto source : sources) {
            CHECK(fixture.parse(source) == DUX_STATUS_ERROR);
            CHECK(fixture.vm.instructions.empty());
            CHECK(fixture.vm.error_line == 1);
            CHECK(fixture.vm.error_column == 1);
        }
    }

    void test_error_location_after_valid_instruction() {
        ParserFixture fixture;

        CHECK(fixture.parse(
            "REM comment\n"
            "\n"
            "STRING valid\n"
            " \tINVALID\n"
        ) == DUX_STATUS_ERROR);

        CHECK(fixture.vm.status == DUX_STATUS_ERROR);
        CHECK(fixture.vm.error_line == 4);
        CHECK(fixture.vm.error_column == 3);

        CHECK(fixture.vm.instructions.size() == 1);
        CHECK(fixture.vm.pc == 0);
    }

    void test_text_limit() {
        ParserFixture fixture;
        fixture.vm.config.max_text_bytes = 3;

        CHECK(fixture.parse("STRING abc") == DUX_STATUS_READY);
        CHECK(fixture.text(0) == "abc");

        CHECK(fixture.parse("STRING abcd") == DUX_STATUS_ERROR);
        CHECK(fixture.vm.instructions.empty());
        CHECK(fixture.vm.error_line == 1);

        fixture.vm.config.max_text_bytes = 0;

        CHECK(fixture.parse("STRING") == DUX_STATUS_READY);
        CHECK(fixture.parse("STRING a") == DUX_STATUS_ERROR);
    }

    void test_instruction_limit() {
        ParserFixture fixture;
        fixture.vm.config.max_instructions = 1;

        CHECK(fixture.parse(
            "REM comment\n"
            "\n"
            "ENTER\n"
            "REM another comment"
        ) == DUX_STATUS_READY);
        CHECK(fixture.vm.instructions.size() == 1);

        CHECK(fixture.parse("ENTER\nENTER\n") == DUX_STATUS_ERROR);
        CHECK(fixture.vm.instructions.size() == 1);
        CHECK(fixture.vm.error_line == 2);

        fixture.vm.config.max_instructions = 0;

        CHECK(fixture.parse("REM allowed\n") == DUX_STATUS_FINISHED);
        CHECK(fixture.parse("ENTER\n") == DUX_STATUS_ERROR);
    }

    void test_reset_between_parses() {
        ParserFixture fixture;

        CHECK(fixture.parse("INVALID") == DUX_STATUS_ERROR);

        CHECK(fixture.parse("STRING recovered") == DUX_STATUS_READY);
        CHECK(fixture.vm.instructions.size() == 1);
        CHECK(fixture.text(0) == "recovered");
        CHECK(fixture.vm.error_line == 0);
        CHECK(fixture.vm.error_column == 0);
        CHECK(std::string_view(fixture.vm.error_message).empty());
    }
}

int main() {
    test_empty_and_comment_only_sources();
    test_basic_instructions();
    test_crlf_indentation_and_no_final_newline();
    test_string_preserves_literal_text();
    test_delay_boundaries();
    test_invalid_delay_arguments();
    test_invalid_commands_and_arguments();
    test_error_location_after_valid_instruction();
    test_text_limit();
    test_instruction_limit();
    test_reset_between_parses();

    std::puts("All parser tests passed");
    return EXIT_SUCCESS;
}