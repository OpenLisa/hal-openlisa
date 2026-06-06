/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/hal.h>

struct openlisa_hal_version openlisa_hal_get_version(void)
{
	return (struct openlisa_hal_version){
		.major = OPENLISA_HAL_VERSION_MAJOR,
		.minor = OPENLISA_HAL_VERSION_MINOR,
		.patch = OPENLISA_HAL_VERSION_PATCH,
	};
}

enum openlisa_soc_family openlisa_hal_build_soc(void)
{
#if defined(OPENLISA_BUILD_SOC_ARCS)
	return OPENLISA_SOC_ARCS;
#elif defined(OPENLISA_BUILD_SOC_VENUSA)
	return OPENLISA_SOC_VENUSA;
#else
	return OPENLISA_SOC_NONE;
#endif
}

const char *openlisa_hal_soc_name(enum openlisa_soc_family family)
{
	switch (family) {
	case OPENLISA_SOC_ARCS:
		return "Listenai ARCS Series";
	case OPENLISA_SOC_VENUSA:
		return "Listenai VenusA Series";
	case OPENLISA_SOC_NONE:
	default:
		return "No Listenai SoC selected";
	}
}
