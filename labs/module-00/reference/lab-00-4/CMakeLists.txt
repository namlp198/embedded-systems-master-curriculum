cmake_minimum_required(VERSION 3.20)
project(lab_00_4 C)
set(CMAKE_C_STANDARD 11)

include(FetchContent)
FetchContent_Declare(unity GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git GIT_TAG v2.6.0)
FetchContent_MakeAvailable(unity)

set(BITS_DIR ${CMAKE_SOURCE_DIR}/../../../../starter/host-test/src CACHE PATH "Thu muc chua bits.c/bits.h")
add_executable(test_bits test_bits.c ${BITS_DIR}/bits.c)
target_include_directories(test_bits PRIVATE ${BITS_DIR})
target_compile_options(test_bits PRIVATE -Wall -Wextra -Wconversion -Wshadow -Werror)
target_link_libraries(test_bits unity)

enable_testing()
add_test(NAME test_bits COMMAND test_bits)
