/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_CLOCK_H
#define OPENLISA_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_CLOCK_PERI_CLK_CFG_COUNT 7U

#define OPENLISA_ARCS_PERI_CLK_CFG6 6U
#define OPENLISA_ARCS_GPIO0_CLK_GATE (1U << 8)
#define OPENLISA_ARCS_GPIO1_CLK_GATE (1U << 9)

struct openlisa_clock_regs {
	volatile uint32_t test_ctrl;
	volatile uint32_t sw_reset_cp0;
	volatile uint32_t sw_reset_cp1;
	volatile uint32_t sw_reset_cp2;
	volatile uint32_t peri_clk_cfg[OPENLISA_CLOCK_PERI_CLK_CFG_COUNT];
};

int32_t openlisa_clock_set_gate(volatile struct openlisa_clock_regs *regs,
				uint32_t peri_cfg_index, uint32_t mask,
				bool enable);
uint32_t openlisa_clock_gate_status(
	volatile const struct openlisa_clock_regs *regs,
	uint32_t peri_cfg_index, uint32_t mask);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_CLOCK_H */
