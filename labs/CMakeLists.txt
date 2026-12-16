cmake_minimum_required(VERSION 3.20)
project(curriculum_labs C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Build host test cho cac lab C thuan (Module 01, 02). Lab cho board nam o thu muc rieng.
#   cmake -S labs -B build/labs -G Ninja
#   cmake -S labs -B build/labs -DM01_IMPL_DIR=<src cua ban> -DM02_IMPL_DIR=<src cua ban>
option(LABS_STRICT "Them -fanalyzer (GCC >= 10)" OFF)

include(FetchContent)
FetchContent_Declare(unity GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git GIT_TAG v2.6.0)
FetchContent_MakeAvailable(unity)
target_compile_definitions(unity PUBLIC UNITY_INCLUDE_DOUBLE UNITY_DOUBLE_PRECISION=1e-9)

set(LABS_WARN -Wall -Wextra -Wconversion -Wshadow -Wpedantic -Werror)
if(LABS_STRICT)
  list(APPEND LABS_WARN -fanalyzer)
endif()

find_package(Threads REQUIRED)
enable_testing()

# labs_test(<ten> <thu muc impl> <test file> <nguon impl...> [LIBS ...] [INCLUDES ...])
# Bo qua (khong loi) neu thieu file impl: ban chua lam lab do.
function(labs_test name impl_dir test_file)
  cmake_parse_arguments(A "" "" "SOURCES;LIBS;INCLUDES" ${ARGN})
  set(srcs ${test_file})
  foreach(s ${A_SOURCES})
    if(NOT EXISTS ${impl_dir}/${s})
      message(STATUS "[${name}] thieu ${impl_dir}/${s}: bo qua")
      return()
    endif()
    list(APPEND srcs ${impl_dir}/${s})
  endforeach()
  add_executable(${name} ${srcs})
  target_include_directories(${name} PRIVATE ${A_INCLUDES})
  target_compile_options(${name} PRIVATE ${LABS_WARN})
  target_link_libraries(${name} PRIVATE unity Threads::Threads m ${A_LIBS})   # m: Linux khong tu link libm
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES TIMEOUT 120)
endfunction()

add_subdirectory(module-01)
add_subdirectory(module-02)
add_subdirectory(module-03)
add_subdirectory(module-04)
