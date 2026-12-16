cmake_minimum_required(VERSION 3.20)
project(blink C ASM)
set(CMAKE_C_STANDARD 11)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Debug (-Og -g3) hoac Release (-O2 -g3)" FORCE)
endif()
set(CMAKE_C_FLAGS_DEBUG "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE "-O2 -g3")
option(DEMO_NO_VOLATILE "Bo volatile cua g_ms (Engineering Challenge 4)" OFF)

# Header thanh ghi, startup va system file cua ST (khong phai HAL). Can mang lan dau.
# SOURCE_SUBDIR tro toi thu muc khong co CMakeLists.txt: chi tai ve, khong add_subdirectory.
include(FetchContent)
FetchContent_Declare(cmsis_core
  GIT_REPOSITORY https://github.com/STMicroelectronics/cmsis-core.git
  GIT_TAG v5.9.0_20250520 GIT_SHALLOW TRUE SOURCE_SUBDIR Include)
FetchContent_Declare(cmsis_device_f4
  GIT_REPOSITORY https://github.com/STMicroelectronics/cmsis-device-f4.git
  GIT_TAG v2.6.12 GIT_SHALLOW TRUE SOURCE_SUBDIR Include)
FetchContent_MakeAvailable(cmsis_core cmsis_device_f4)

add_executable(blink.elf
  src/main.c
  src/init_stub.c
  ${cmsis_device_f4_SOURCE_DIR}/Source/Templates/system_stm32f4xx.c
  ${cmsis_device_f4_SOURCE_DIR}/Source/Templates/gcc/startup_stm32f446xx.s)

target_include_directories(blink.elf SYSTEM PRIVATE
  ${cmsis_core_SOURCE_DIR}/Include ${cmsis_device_f4_SOURCE_DIR}/Include)
target_compile_definitions(blink.elf PRIVATE STM32F446xx $<$<BOOL:${DEMO_NO_VOLATILE}>:DEMO_NO_VOLATILE>)
target_compile_options(blink.elf PRIVATE $<$<COMPILE_LANGUAGE:C>:-Werror>)

set(LD_SCRIPT ${CMAKE_SOURCE_DIR}/ld/STM32F446RETx_FLASH.ld)
target_link_options(blink.elf PRIVATE -T${LD_SCRIPT} -nostartfiles -Wl,--fatal-warnings)
set_target_properties(blink.elf PROPERTIES LINK_DEPENDS ${LD_SCRIPT})

add_custom_command(TARGET blink.elf POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O binary blink.elf blink.bin
  COMMAND ${CMAKE_SIZE} blink.elf)

# cmake --build build --target flash
find_program(OPENOCD openocd)
find_program(CUBEPROG STM32_Programmer_CLI)
# OpenOCD kem STM32CubeIDE bi de quy vo han voi stlink.cfg, phai dung stlink-dap.cfg.
if(OPENOCD MATCHES "stm32cube")
  set(OPENOCD_INTERFACE interface/stlink-dap.cfg CACHE STRING "File cau hinh ST-LINK")
else()
  set(OPENOCD_INTERFACE interface/stlink.cfg CACHE STRING "File cau hinh ST-LINK")
endif()
if(OPENOCD)
  add_custom_target(flash DEPENDS blink.elf USES_TERMINAL
    COMMAND ${OPENOCD} -f ${OPENOCD_INTERFACE} -f target/stm32f4x.cfg
            -c "program blink.elf verify reset exit")
elseif(CUBEPROG)
  add_custom_target(flash DEPENDS blink.elf USES_TERMINAL
    COMMAND ${CUBEPROG} -c port=SWD -w blink.elf -v -rst)
endif()
