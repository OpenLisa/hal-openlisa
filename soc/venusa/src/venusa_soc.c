/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/soc/venusa.h>

static const struct openlisa_soc_descriptor venusa_descriptor = {
	.family = OPENLISA_SOC_VENUSA,
	.name = "venusa",
	.series = "Listenai VenusA Series",
};

const struct openlisa_soc_descriptor *openlisa_venusa_soc_descriptor(void)
{
	return &venusa_descriptor;
}
