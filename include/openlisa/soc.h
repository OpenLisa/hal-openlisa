/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_SOC_H
#define OPENLISA_SOC_H

#ifdef __cplusplus
extern "C" {
#endif

enum openlisa_soc_family {
	OPENLISA_SOC_NONE = 0,
	OPENLISA_SOC_ARCS = 1,
	OPENLISA_SOC_VENUSA = 2,
};

struct openlisa_soc_descriptor {
	enum openlisa_soc_family family;
	const char *name;
	const char *series;
};

enum openlisa_soc_family openlisa_hal_build_soc(void);
const char *openlisa_hal_soc_name(enum openlisa_soc_family family);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_SOC_H */
