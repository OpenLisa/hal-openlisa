/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_IOMUX_H
#define OPENLISA_IOMUX_H

#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_IOMUX_FUNC_GPIO 0U
#define OPENLISA_IOMUX_FUNC_MAX 31U
#define OPENLISA_IOMUX_AON_FUNC_NORMAL 5U

#define OPENLISA_IOMUX_FUNC_MASK 0x1fU
#define OPENLISA_IOMUX_PULL_MASK (0x7U << 16)
#define OPENLISA_IOMUX_PULL_NONE_BITS (0x4U << 16)
#define OPENLISA_IOMUX_PULL_UP_BITS (0x6U << 16)
#define OPENLISA_IOMUX_PULL_DOWN_BITS (0x5U << 16)

enum openlisa_iomux_pull {
	OPENLISA_IOMUX_PULL_NONE,
	OPENLISA_IOMUX_PULL_UP,
	OPENLISA_IOMUX_PULL_DOWN,
};

int32_t openlisa_iomux_set_function(volatile uint32_t *pin_reg,
				    uint32_t function);
int32_t openlisa_iomux_set_pull(volatile uint32_t *pin_reg,
				enum openlisa_iomux_pull pull);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_IOMUX_H */
