cmake_minimum_required(VERSION 3.20)
project(host_test C)
set(CMAKE_C_STANDARD 11)
add_compile_options(-Wall -Wextra -Wconversion -Wshadow -Werror)

include(FetchContent)
FetchContent_Declare(unity GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git GIT_TAG v2.6.0)
FetchContent_MakeAvailable(unity)

add_library(bits src/bits.c)
target_include_directories(bits PUBLIC src)

enable_testing()
add_executable(test_bits test/test_bits.c)
target_link_libraries(test_bits bits unity)
add_test(NAME test_bits COMMAND test_bits)
