# SPDX-License-Identifier: Apache-2.0

if(DEFINED ZEPHYR_BASE)
  zephyr_library_include_directories(include)
  zephyr_library_sources(src/venusa_soc.c)
else()
  target_include_directories(openlisa_hal PUBLIC include)
  target_sources(openlisa_hal PRIVATE src/venusa_soc.c)
endif()
