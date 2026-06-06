# SPDX-License-Identifier: Apache-2.0

add_executable(openlisa_gpio_test test_gpio.c)
target_link_libraries(openlisa_gpio_test PRIVATE openlisa_hal)
add_test(NAME openlisa_gpio_test COMMAND openlisa_gpio_test)
