# SPDX-License-Identifier: Apache-2.0

add_executable(openlisa_clock_test test_clock.c)
target_link_libraries(openlisa_clock_test PRIVATE openlisa_hal)
add_test(NAME openlisa_clock_test COMMAND openlisa_clock_test)
