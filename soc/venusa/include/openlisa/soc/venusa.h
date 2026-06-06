/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_SOC_VENUSA_H
#define OPENLISA_SOC_VENUSA_H

#include <openlisa/soc.h>

#ifdef __cplusplus
extern "C" {
#endif

enum openlisa_venusa_hart_id {
	OPENLISA_VENUSA_HART_AP = 0,
	OPENLISA_VENUSA_HART_CP = 1,
};

const struct openlisa_soc_descriptor *openlisa_venusa_soc_descriptor(void);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_SOC_VENUSA_H */
