/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/iomux.h>

int32_t openlisa_iomux_set_function(volatile uint32_t *pin_reg,
				    uint32_t function)
{
	uint32_t value;

	if ((pin_reg == NULL) || (function > OPENLISA_IOMUX_FUNC_MAX)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	value = *pin_reg;
	value &= ~OPENLISA_IOMUX_FUNC_MASK;
	value |= function & OPENLISA_IOMUX_FUNC_MASK;
	*pin_reg = value;

	return OPENLISA_OK;
}

int32_t openlisa_iomux_set_pull(volatile uint32_t *pin_reg,
				enum openlisa_iomux_pull pull)
{
	uint32_t value;
	uint32_t pull_bits;

	if (pin_reg == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	switch (pull) {
	case OPENLISA_IOMUX_PULL_NONE:
		pull_bits = OPENLISA_IOMUX_PULL_NONE_BITS;
		break;
	case OPENLISA_IOMUX_PULL_UP:
		pull_bits = OPENLISA_IOMUX_PULL_UP_BITS;
		break;
	case OPENLISA_IOMUX_PULL_DOWN:
		pull_bits = OPENLISA_IOMUX_PULL_DOWN_BITS;
		break;
	default:
		return OPENLISA_ERROR_PARAMETER;
	}

	value = *pin_reg;
	value &= ~OPENLISA_IOMUX_PULL_MASK;
	value |= pull_bits;
	*pin_reg = value;

	return OPENLISA_OK;
}
