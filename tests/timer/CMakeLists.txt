# SPDX-License-Identifier: Apache-2.0

add_executable(openlisa_timer_test test_timer.c)
target_link_libraries(openlisa_timer_test PRIVATE openlisa_hal)
add_test(NAME openlisa_timer_test COMMAND openlisa_timer_test)
