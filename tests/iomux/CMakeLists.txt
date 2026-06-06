# SPDX-License-Identifier: Apache-2.0

add_executable(openlisa_iomux_test test_iomux.c)
target_link_libraries(openlisa_iomux_test PRIVATE openlisa_hal)
add_test(NAME openlisa_iomux_test COMMAND openlisa_iomux_test)
