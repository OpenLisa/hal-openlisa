/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/clock.h>

static bool openlisa_clock_index_valid(uint32_t peri_cfg_index)
{
	return peri_cfg_index < OPENLISA_CLOCK_PERI_CLK_CFG_COUNT;
}

int32_t openlisa_clock_set_gate(volatile struct openlisa_clock_regs *regs,
				uint32_t peri_cfg_index, uint32_t mask,
				bool enable)
{
	uint32_t value;

	if ((regs == NULL) || !openlisa_clock_index_valid(peri_cfg_index)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	value = regs->peri_clk_cfg[peri_cfg_index];
	if (enable) {
		value |= mask;
	} else {
		value &= ~mask;
	}
	regs->peri_clk_cfg[peri_cfg_index] = value;

	return OPENLISA_OK;
}

uint32_t openlisa_clock_gate_status(
	volatile const struct openlisa_clock_regs *regs,
	uint32_t peri_cfg_index, uint32_t mask)
{
	if ((regs == NULL) || !openlisa_clock_index_valid(peri_cfg_index)) {
		return 0;
	}

	return regs->peri_clk_cfg[peri_cfg_index] & mask;
}
