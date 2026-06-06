# SPDX-License-Identifier: Apache-2.0

if(DEFINED ZEPHYR_BASE)
  if(NOT CONFIG_OPENLISA_HAL)
    return()
  endif()

  zephyr_library_named(openlisa_hal)

  zephyr_library_include_directories(include)
  zephyr_library_sources(
    src/openlisa_clock.c
    src/openlisa_hal.c
    src/openlisa_gpio.c
    src/openlisa_iomux.c
    src/openlisa_platform.c
    src/openlisa_timer.c
    src/openlisa_uart.c
    src/openlisa_watchdog.c
  )

  zephyr_library_compile_definitions_ifdef(
    CONFIG_OPENLISA_HAL_ARCS
    OPENLISA_BUILD_SOC_ARCS=1
  )
  zephyr_library_compile_definitions_ifdef(
    CONFIG_OPENLISA_HAL_VENUSA
    OPENLISA_BUILD_SOC_VENUSA=1
  )

  add_subdirectory_ifdef(CONFIG_OPENLISA_HAL_ARCS soc/arcs)
  add_subdirectory_ifdef(CONFIG_OPENLISA_HAL_VENUSA soc/venusa)
  add_subdirectory_ifdef(CONFIG_OPENLISA_HAL_ZEPHYR_PORT port/zephyr)
  add_subdirectory_ifdef(CONFIG_GPIO_OPENLISA zephyr/drivers/gpio)
  add_subdirectory_ifdef(CONFIG_UART_OPENLISA zephyr/drivers/serial)
  add_subdirectory_ifdef(CONFIG_WDT_OPENLISA zephyr/drivers/watchdog)
  return()
endif()

cmake_minimum_required(VERSION 3.20)
project(openlisa_hal LANGUAGES C)

set(OPENLISA_SOC "" CACHE STRING "OpenLISA SoC family: arcs or venusa")
set_property(CACHE OPENLISA_SOC PROPERTY STRINGS "" arcs venusa)

add_library(openlisa_hal STATIC
  src/openlisa_clock.c
  src/openlisa_hal.c
  src/openlisa_gpio.c
  src/openlisa_iomux.c
  src/openlisa_platform.c
  src/openlisa_timer.c
  src/openlisa_uart.c
  src/openlisa_watchdog.c
)
target_include_directories(openlisa_hal PUBLIC include)

if(OPENLISA_SOC STREQUAL "arcs")
  target_compile_definitions(openlisa_hal PRIVATE OPENLISA_BUILD_SOC_ARCS=1)
  add_subdirectory(soc/arcs)
elseif(OPENLISA_SOC STREQUAL "venusa")
  target_compile_definitions(openlisa_hal PRIVATE OPENLISA_BUILD_SOC_VENUSA=1)
  add_subdirectory(soc/venusa)
elseif(NOT OPENLISA_SOC STREQUAL "")
  message(FATAL_ERROR "Unsupported OPENLISA_SOC='${OPENLISA_SOC}'")
endif()

option(OPENLISA_ENABLE_TESTS "Build OpenLISA host tests" OFF)
if(OPENLISA_ENABLE_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
