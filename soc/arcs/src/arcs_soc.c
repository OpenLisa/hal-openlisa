/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/soc/arcs.h>

static const struct openlisa_soc_descriptor arcs_descriptor = {
	.family = OPENLISA_SOC_ARCS,
	.name = "arcs",
	.series = "Listenai ARCS Series",
};

const struct openlisa_soc_descriptor *openlisa_arcs_soc_descriptor(void)
{
	return &arcs_descriptor;
}
