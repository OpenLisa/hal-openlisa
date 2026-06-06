/* SPDX-License-Identifier: Apache-2.0 */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include <openlisa/clock.h>

static void test_layout(void)
{
	assert(offsetof(struct openlisa_clock_regs, sw_reset_cp2) == 0x0c);
	assert(offsetof(struct openlisa_clock_regs, peri_clk_cfg[0]) == 0x10);
	assert(offsetof(struct openlisa_clock_regs,
			peri_clk_cfg[OPENLISA_ARCS_PERI_CLK_CFG6]) == 0x28);
}

static void test_gate_bits(void)
{
	struct openlisa_clock_regs regs = { 0 };

	assert(openlisa_clock_set_gate(&regs, OPENLISA_ARCS_PERI_CLK_CFG6,
				       OPENLISA_ARCS_GPIO0_CLK_GATE, true) ==
	       OPENLISA_OK);
	assert(regs.peri_clk_cfg[OPENLISA_ARCS_PERI_CLK_CFG6] ==
	       OPENLISA_ARCS_GPIO0_CLK_GATE);
	assert(openlisa_clock_gate_status(&regs, OPENLISA_ARCS_PERI_CLK_CFG6,
					  OPENLISA_ARCS_GPIO0_CLK_GATE) != 0U);

	assert(openlisa_clock_set_gate(&regs, OPENLISA_ARCS_PERI_CLK_CFG6,
				       OPENLISA_ARCS_GPIO1_CLK_GATE, true) ==
	       OPENLISA_OK);
	assert(regs.peri_clk_cfg[OPENLISA_ARCS_PERI_CLK_CFG6] ==
	       (OPENLISA_ARCS_GPIO0_CLK_GATE | OPENLISA_ARCS_GPIO1_CLK_GATE));

	assert(openlisa_clock_set_gate(&regs, OPENLISA_ARCS_PERI_CLK_CFG6,
				       OPENLISA_ARCS_GPIO0_CLK_GATE, false) ==
	       OPENLISA_OK);
	assert(regs.peri_clk_cfg[OPENLISA_ARCS_PERI_CLK_CFG6] ==
	       OPENLISA_ARCS_GPIO1_CLK_GATE);
}

static void test_errors(void)
{
	struct openlisa_clock_regs regs = { 0 };

	assert(openlisa_clock_set_gate(NULL, 0, 0, true) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_clock_set_gate(&regs,
				       OPENLISA_CLOCK_PERI_CLK_CFG_COUNT,
				       0, true) == OPENLISA_ERROR_PARAMETER);
	assert(openlisa_clock_gate_status(NULL, 0, UINT32_MAX) == 0);
	assert(openlisa_clock_gate_status(&regs,
					  OPENLISA_CLOCK_PERI_CLK_CFG_COUNT,
					  UINT32_MAX) == 0);
}

int main(void)
{
	test_layout();
	test_gate_bits();
	test_errors();

	return 0;
}
