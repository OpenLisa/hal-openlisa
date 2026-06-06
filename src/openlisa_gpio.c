/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/gpio.h>

uint32_t openlisa_gpio_pin_mask_from_count(uint32_t pin_count)
{
	if (pin_count >= 32U) {
		return UINT32_MAX;
	}

	if (pin_count == 0U) {
		return 0;
	}

	return (1U << pin_count) - 1U;
}

int32_t openlisa_gpio_pin_mask(uint32_t pin, uint32_t pin_count,
			       uint32_t *mask)
{
	if ((mask == NULL) || (pin_count == 0U) || (pin_count > 32U) ||
	    (pin >= pin_count)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	*mask = 1U << pin;

	return OPENLISA_OK;
}

int32_t openlisa_gpio_set_direction(volatile struct openlisa_gpio_regs *regs,
				    uint32_t mask,
				    enum openlisa_gpio_direction direction)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	switch (direction) {
	case OPENLISA_GPIO_DIRECTION_INPUT:
		regs->channel_dir &= ~mask;
		return OPENLISA_OK;
	case OPENLISA_GPIO_DIRECTION_OUTPUT:
		regs->channel_dir |= mask;
		return OPENLISA_OK;
	default:
		return OPENLISA_ERROR_UNSUPPORTED;
	}
}

int32_t openlisa_gpio_set_pull(volatile struct openlisa_gpio_regs *regs,
			       uint32_t mask, enum openlisa_gpio_pull pull)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	switch (pull) {
	case OPENLISA_GPIO_PULL_NONE:
		regs->pull_enable &= ~mask;
		return OPENLISA_OK;
	case OPENLISA_GPIO_PULL_UP:
		regs->pull_type &= ~mask;
		regs->pull_enable |= mask;
		return OPENLISA_OK;
	case OPENLISA_GPIO_PULL_DOWN:
		regs->pull_type |= mask;
		regs->pull_enable |= mask;
		return OPENLISA_OK;
	default:
		return OPENLISA_ERROR_UNSUPPORTED;
	}
}

int32_t openlisa_gpio_configure_pin(volatile struct openlisa_gpio_regs *regs,
				    uint32_t pin, uint32_t pin_count,
				    const struct openlisa_gpio_config *cfg)
{
	uint32_t mask;
	int32_t ret;

	if ((regs == NULL) || (cfg == NULL)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	ret = openlisa_gpio_pin_mask(pin, pin_count, &mask);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	ret = openlisa_gpio_set_pull(regs, mask, cfg->pull);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	if (cfg->direction == OPENLISA_GPIO_DIRECTION_OUTPUT &&
	    cfg->output_init) {
		if (cfg->output_value) {
			regs->data_out_set = mask;
		} else {
			regs->data_out_clear = mask;
		}
	}

	ret = openlisa_gpio_set_debounce(regs, mask, cfg->debounce);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	return openlisa_gpio_set_direction(regs, mask, cfg->direction);
}

uint32_t openlisa_gpio_port_get_raw(volatile const struct openlisa_gpio_regs *regs)
{
	if (regs == NULL) {
		return 0;
	}

	return regs->data_in;
}

uint32_t openlisa_gpio_port_get_output(volatile const struct openlisa_gpio_regs *regs)
{
	if (regs == NULL) {
		return 0;
	}

	return regs->data_out;
}

int32_t openlisa_gpio_port_set_masked_raw(volatile struct openlisa_gpio_regs *regs,
					  uint32_t mask, uint32_t value)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->data_out = (regs->data_out & ~mask) | (value & mask);

	return OPENLISA_OK;
}

int32_t openlisa_gpio_port_set_bits_raw(volatile struct openlisa_gpio_regs *regs,
					uint32_t mask)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->data_out_set = mask;

	return OPENLISA_OK;
}

int32_t openlisa_gpio_port_clear_bits_raw(volatile struct openlisa_gpio_regs *regs,
					  uint32_t mask)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->data_out_clear = mask;

	return OPENLISA_OK;
}

int32_t openlisa_gpio_port_toggle_bits(volatile struct openlisa_gpio_regs *regs,
				       uint32_t mask)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->data_out ^= mask;

	return OPENLISA_OK;
}

int32_t openlisa_gpio_configure_interrupt(
	volatile struct openlisa_gpio_regs *regs,
	uint32_t pin,
	uint32_t pin_count,
	enum openlisa_gpio_interrupt_mode mode)
{
	uint32_t mask;
	uint32_t mode_reg;
	uint32_t mode_shift;
	int32_t ret;

	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	ret = openlisa_gpio_pin_mask(pin, pin_count, &mask);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	if ((mode != OPENLISA_GPIO_INTERRUPT_NONE) &&
	    (mode != OPENLISA_GPIO_INTERRUPT_HIGH_LEVEL) &&
	    (mode != OPENLISA_GPIO_INTERRUPT_LOW_LEVEL) &&
	    (mode != OPENLISA_GPIO_INTERRUPT_FALLING_EDGE) &&
	    (mode != OPENLISA_GPIO_INTERRUPT_RISING_EDGE) &&
	    (mode != OPENLISA_GPIO_INTERRUPT_BOTH_EDGES)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	mode_reg = pin / 8U;
	mode_shift = (pin % 8U) * 4U;
	regs->intr_mode[mode_reg] =
		(regs->intr_mode[mode_reg] &
		 ~(OPENLISA_GPIO_INTR_MODE_MASK << mode_shift)) |
		((uint32_t)mode << mode_shift);

	if (mode == OPENLISA_GPIO_INTERRUPT_NONE) {
		regs->intr_enable &= ~mask;
		regs->intr_status = mask;
	} else {
		regs->intr_status = mask;
		regs->intr_enable |= mask;
	}

	return OPENLISA_OK;
}

void openlisa_gpio_disable_interrupts(volatile struct openlisa_gpio_regs *regs,
				      uint32_t mask)
{
	if (regs == NULL) {
		return;
	}

	regs->intr_enable &= ~mask;
}

uint32_t openlisa_gpio_interrupt_status(
	volatile const struct openlisa_gpio_regs *regs)
{
	if (regs == NULL) {
		return 0;
	}

	return regs->intr_status;
}

void openlisa_gpio_clear_interrupts(volatile struct openlisa_gpio_regs *regs,
				    uint32_t mask)
{
	if (regs == NULL) {
		return;
	}

	regs->intr_status = mask;
}

int32_t openlisa_gpio_set_debounce(volatile struct openlisa_gpio_regs *regs,
				   uint32_t mask, bool enable)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if (enable) {
		regs->debounce_enable |= mask;
	} else {
		regs->debounce_enable &= ~mask;
	}

	return OPENLISA_OK;
}

int32_t openlisa_gpio_set_debounce_clock(volatile struct openlisa_gpio_regs *regs,
					 bool use_pclk, uint8_t prescale)
{
	uint32_t ctrl;

	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	ctrl = prescale & OPENLISA_GPIO_DEBOUNCE_CTRL_PRESCALE_MASK;
	if (use_pclk) {
		ctrl |= OPENLISA_GPIO_DEBOUNCE_CTRL_CLK_PCLK;
	}

	regs->debounce_ctrl = ctrl;

	return OPENLISA_OK;
}
