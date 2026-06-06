/* SPDX-License-Identifier: Apache-2.0 */

#include <assert.h>
#include <stdint.h>

#include <openlisa/iomux.h>

static void test_function_select(void)
{
	uint32_t pin_reg = 0xffffffe0U;

	assert(openlisa_iomux_set_function(&pin_reg, 2) == OPENLISA_OK);
	assert(pin_reg == 0xffffffe2U);

	assert(openlisa_iomux_set_function(&pin_reg, OPENLISA_IOMUX_FUNC_GPIO) ==
	       OPENLISA_OK);
	assert((pin_reg & OPENLISA_IOMUX_FUNC_MASK) == 0);
}

static void test_pull_mode(void)
{
	uint32_t pin_reg = UINT32_MAX;

	assert(openlisa_iomux_set_pull(&pin_reg, OPENLISA_IOMUX_PULL_NONE) ==
	       OPENLISA_OK);
	assert((pin_reg & OPENLISA_IOMUX_PULL_MASK) ==
	       OPENLISA_IOMUX_PULL_NONE_BITS);

	assert(openlisa_iomux_set_pull(&pin_reg, OPENLISA_IOMUX_PULL_UP) ==
	       OPENLISA_OK);
	assert((pin_reg & OPENLISA_IOMUX_PULL_MASK) ==
	       OPENLISA_IOMUX_PULL_UP_BITS);

	assert(openlisa_iomux_set_pull(&pin_reg, OPENLISA_IOMUX_PULL_DOWN) ==
	       OPENLISA_OK);
	assert((pin_reg & OPENLISA_IOMUX_PULL_MASK) ==
	       OPENLISA_IOMUX_PULL_DOWN_BITS);
}

static void test_errors(void)
{
	uint32_t pin_reg = 0;

	assert(openlisa_iomux_set_function(NULL, 0) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_iomux_set_function(&pin_reg,
					   OPENLISA_IOMUX_FUNC_MAX + 1U) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_iomux_set_pull(NULL, OPENLISA_IOMUX_PULL_NONE) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_iomux_set_pull(&pin_reg, 99) ==
	       OPENLISA_ERROR_PARAMETER);
}

int main(void)
{
	test_function_select();
	test_pull_mode();
	test_errors();

	return 0;
}
