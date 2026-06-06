/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_SOC_ARCS_H
#define OPENLISA_SOC_ARCS_H

#include <openlisa/soc.h>

#ifdef __cplusplus
extern "C" {
#endif

enum openlisa_arcs_core_id {
	OPENLISA_ARCS_CORE_AP = 0,
	OPENLISA_ARCS_CORE_CP = 1,
};

const struct openlisa_soc_descriptor *openlisa_arcs_soc_descriptor(void);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_SOC_ARCS_H */
