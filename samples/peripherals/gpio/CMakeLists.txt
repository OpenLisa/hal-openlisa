# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic CACHE INTERNAL "")
set(CMAKE_SYSTEM_PROCESSOR riscv CACHE INTERNAL "")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(OPENLISA_TOOLCHAIN_PREFIX "" CACHE STRING "RISC-V toolchain prefix, such as riscv64-zephyr-elf-")

set(_openlisa_toolchain_hints)
if(DEFINED ENV{ZEPHYR_SDK_INSTALL_DIR})
  list(APPEND _openlisa_toolchain_hints
    "$ENV{ZEPHYR_SDK_INSTALL_DIR}/gnu/riscv64-zephyr-elf/bin"
  )
endif()
if(DEFINED ENV{HOME})
  file(GLOB _openlisa_home_sdk_bins "$ENV{HOME}/zephyr-sdk-*/gnu/riscv64-zephyr-elf/bin")
  list(APPEND _openlisa_toolchain_hints ${_openlisa_home_sdk_bins})
endif()

if(NOT CMAKE_C_COMPILER)
  if(OPENLISA_TOOLCHAIN_PREFIX)
    set(_openlisa_toolchain_prefix "${OPENLISA_TOOLCHAIN_PREFIX}")
  else()
    find_program(_openlisa_riscv_gcc
      NAMES riscv64-zephyr-elf-gcc riscv64-unknown-elf-gcc
      HINTS ${_openlisa_toolchain_hints}
    )
    if(NOT _openlisa_riscv_gcc)
      message(FATAL_ERROR "RISC-V GCC not found. Set OPENLISA_TOOLCHAIN_PREFIX or CMAKE_C_COMPILER.")
    endif()
    string(REGEX REPLACE "gcc$" "" _openlisa_toolchain_prefix "${_openlisa_riscv_gcc}")
  endif()

  set(CMAKE_C_COMPILER "${_openlisa_toolchain_prefix}gcc" CACHE FILEPATH "" FORCE)
  set(CMAKE_ASM_COMPILER "${_openlisa_toolchain_prefix}gcc" CACHE FILEPATH "" FORCE)
  set(CMAKE_OBJCOPY "${_openlisa_toolchain_prefix}objcopy" CACHE FILEPATH "" FORCE)
endif()

project(openlisa_gpio_sample LANGUAGES C ASM)

if(NOT CMAKE_OBJCOPY)
  get_filename_component(_openlisa_compiler_dir "${CMAKE_C_COMPILER}" DIRECTORY)
  find_program(CMAKE_OBJCOPY
    NAMES riscv64-zephyr-elf-objcopy riscv64-unknown-elf-objcopy
    HINTS "${_openlisa_compiler_dir}" ${_openlisa_toolchain_hints}
    REQUIRED
  )
endif()

get_filename_component(_openlisa_toolchain_dir "${CMAKE_C_COMPILER}" DIRECTORY)
get_filename_component(_openlisa_toolchain_root "${_openlisa_toolchain_dir}" DIRECTORY)
set(_openlisa_default_sysroot "${_openlisa_toolchain_root}/riscv64-zephyr-elf")
if(EXISTS "${_openlisa_default_sysroot}")
  set(OPENLISA_SYSROOT "${_openlisa_default_sysroot}" CACHE PATH "RISC-V sysroot")
endif()

set(OPENLISA_SOC "" CACHE STRING "OpenLISA SoC family: arcs or venusa")
set_property(CACHE OPENLISA_SOC PROPERTY STRINGS arcs venusa)
if(NOT OPENLISA_SOC STREQUAL "arcs" AND NOT OPENLISA_SOC STREQUAL "venusa")
  message(FATAL_ERROR "Set OPENLISA_SOC to 'arcs' or 'venusa'")
endif()

set(OPENLISA_HAL_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." CACHE PATH "OpenLISA HAL root")
get_filename_component(OPENLISA_HAL_ROOT "${OPENLISA_HAL_ROOT}" ABSOLUTE)

if(OPENLISA_SOC STREQUAL "arcs")
  set(OPENLISA_RAM_BASE "0x20010000")
  set(OPENLISA_RAM_SIZE "0x24800")
  set(OPENLISA_BUILD_SOC_DEFINE OPENLISA_BUILD_SOC_ARCS=1)
elseif(OPENLISA_SOC STREQUAL "venusa")
  set(OPENLISA_RAM_BASE "0x20000000")
  set(OPENLISA_RAM_SIZE "128K")
  set(OPENLISA_BUILD_SOC_DEFINE OPENLISA_BUILD_SOC_VENUSA=1)
endif()

set(OPENLISA_FLASH_BASE "0x30000000")
set(OPENLISA_FLASH_SIZE "8M")
set(OPENLISA_STACK_SIZE "4096")

configure_file(
  ${OPENLISA_HAL_ROOT}/samples/hello_world/linker/openlisa_hello_world.ld
  ${CMAKE_CURRENT_BINARY_DIR}/openlisa_gpio_sample.ld
  @ONLY
)

add_subdirectory(${OPENLISA_HAL_ROOT} ${CMAKE_CURRENT_BINARY_DIR}/hal)

add_executable(openlisa_gpio_sample
  ${OPENLISA_HAL_ROOT}/samples/hello_world/src/boot_header.S
  ${OPENLISA_HAL_ROOT}/samples/hello_world/src/startup.S
  ${OPENLISA_HAL_ROOT}/samples/hello_world/src/libc_shim.c
  src/main.c
)
set_target_properties(openlisa_gpio_sample PROPERTIES SUFFIX ".elf")

set(_openlisa_common_options
  -Os
  -g
  -ffreestanding
  -fno-common
  -fno-pic
  -fno-pie
  -fno-asynchronous-unwind-tables
  -ffunction-sections
  -fdata-sections
  -fno-builtin
  -msmall-data-limit=0
  -mabi=ilp32
  -march=rv32imac_zicsr_zifencei
  -mcmodel=medlow
)

if(OPENLISA_SYSROOT)
  list(APPEND _openlisa_common_options "--sysroot=${OPENLISA_SYSROOT}")
endif()

target_compile_options(openlisa_hal PRIVATE ${_openlisa_common_options})
target_compile_options(openlisa_gpio_sample PRIVATE ${_openlisa_common_options})

target_compile_definitions(openlisa_gpio_sample PRIVATE
  ${OPENLISA_BUILD_SOC_DEFINE}
  OPENLISA_BOOT_HART=0
)

target_link_libraries(openlisa_gpio_sample PRIVATE openlisa_hal gcc)
target_link_options(openlisa_gpio_sample PRIVATE
  ${_openlisa_common_options}
  -nostdlib
  -nostartfiles
  -static
  -Wl,--gc-sections
  -Wl,--build-id=none
  -Wl,-no-pie
  -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/openlisa_gpio_sample.map
  -T${CMAKE_CURRENT_BINARY_DIR}/openlisa_gpio_sample.ld
)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(OPENLISA_GPIO_SAMPLE_BIN ${CMAKE_CURRENT_BINARY_DIR}/openlisa_gpio_sample.bin)
add_custom_command(TARGET openlisa_gpio_sample POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:openlisa_gpio_sample> ${OPENLISA_GPIO_SAMPLE_BIN}
  COMMAND ${Python3_EXECUTABLE} ${OPENLISA_HAL_ROOT}/tools/openlisa_patch_image.py ${OPENLISA_GPIO_SAMPLE_BIN}
  BYPRODUCTS ${OPENLISA_GPIO_SAMPLE_BIN}
  COMMENT "Generating OpenLISA GPIO sample binary"
)
