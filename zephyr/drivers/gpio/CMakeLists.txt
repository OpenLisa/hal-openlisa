# SPDX-License-Identifier: Apache-2.0

zephyr_library_amend(${CMAKE_CURRENT_LIST_DIR}/../..)
zephyr_library_sources(gpio_openlisa.c)
zephyr_library_include_directories(${CMAKE_CURRENT_LIST_DIR}/../../../include)
zephyr_library_link_libraries(openlisa_hal)
