# SPDX-License-Identifier: Apache-2.0

add_executable(openlisa_watchdog_test test_watchdog.c)
target_link_libraries(openlisa_watchdog_test PRIVATE openlisa_hal)
add_test(NAME openlisa_watchdog_test COMMAND openlisa_watchdog_test)
