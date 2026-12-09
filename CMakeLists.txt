cmake_minimum_required(VERSION 3.20)
project(Dux VERSION 0.1.0 LANGUAGES C CXX)

option(DUX_BUILD_DEMO "Build the desktop demonstration" ON)

add_library(dux STATIC
        src/api.cpp
        src/core/parser.cpp
        src/core/vm.cpp
)

target_include_directories(dux
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_compile_features(dux PUBLIC cxx_std_20)

set_target_properties(dux PROPERTIES
        CXX_EXTENSIONS OFF
)

if (MSVC)
    target_compile_options(dux PRIVATE /W4 /EHsc)
else()
    target_compile_options(dux PRIVATE -Wall -Wextra -Wpedantic)
endif()

if (DUX_BUILD_DEMO)
    find_package(Threads REQUIRED)

    add_executable(Dux main.cpp
            src/api.cpp)
    target_link_libraries(Dux PRIVATE dux Threads::Threads)
endif()

include(CTest)

if (BUILD_TESTING)
    add_executable(dux_parser_tests tests/parser_tests.cpp)
    target_link_libraries(dux_parser_tests PRIVATE dux)
    target_include_directories(dux_parser_tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    add_test(NAME dux_parser COMMAND dux_parser_tests)

    add_executable(dux_tests tests/vm_tests.cpp)
    target_link_libraries(dux_tests PRIVATE dux)
    add_test(NAME dux_vm COMMAND dux_tests)

    add_executable(dux_c_api_smoke tests/c_api_smoke.c)
    target_link_libraries(dux_c_api_smoke PRIVATE dux)
    set_target_properties(dux_c_api_smoke PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
        LINKER_LANGUAGE CXX
    )
    add_test(NAME dux_c_api COMMAND dux_c_api_smoke)
endif()