/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/timer.h>

static bool openlisa_dual_timer_channel_valid(
	enum openlisa_dual_timer_channel channel)
{
	return (uint32_t)channel < OPENLISA_DUAL_TIMER_CHANNEL_COUNT;
}

static volatile uint32_t *openlisa_dual_timer_control(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel)
{
	return (channel == OPENLISA_DUAL_TIMER_CHANNEL_0) ?
		&regs->control0 : &regs->control1;
}

uint32_t openlisa_systimer_get_count(
	volatile const struct openlisa_systimer_regs *regs)
{
	if (regs == NULL) {
		return 0U;
	}

	return regs->counter;
}

int32_t openlisa_systimer_set_compare(
	volatile struct openlisa_systimer_regs *regs,
	uint32_t compare)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->compare = compare;

	return OPENLISA_OK;
}

int32_t openlisa_dual_timer_configure(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel,
	const struct openlisa_dual_timer_config *config)
{
	uint32_t control;

	if ((regs == NULL) || (config == NULL) ||
	    !openlisa_dual_timer_channel_valid(channel)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if ((uint32_t)config->prescaler > OPENLISA_DUAL_TIMER_PRESCALE_256) {
		return OPENLISA_ERROR_PARAMETER;
	}

	control = ((uint32_t)config->prescaler <<
		   OPENLISA_DUAL_TIMER_CTRL_PRESCALE_SHIFT) &
		  OPENLISA_DUAL_TIMER_CTRL_PRESCALE_MASK;

	if (config->width_32bit) {
		control |= OPENLISA_DUAL_TIMER_CTRL_SIZE_32BIT;
	}

	if (config->interrupt_enable) {
		control |= OPENLISA_DUAL_TIMER_CTRL_INTERRUPT_ENABLE;
	}

	switch (config->mode) {
	case OPENLISA_DUAL_TIMER_MODE_FREE_RUNNING:
		break;
	case OPENLISA_DUAL_TIMER_MODE_PERIODIC:
		control |= OPENLISA_DUAL_TIMER_CTRL_PERIODIC;
		break;
	case OPENLISA_DUAL_TIMER_MODE_ONE_SHOT:
		control |= OPENLISA_DUAL_TIMER_CTRL_ONESHOT;
		break;
	default:
		return OPENLISA_ERROR_PARAMETER;
	}

	*openlisa_dual_timer_control(regs, channel) = control;

	return OPENLISA_OK;
}

int32_t openlisa_dual_timer_set_period(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel,
	uint32_t count)
{
	if ((regs == NULL) || !openlisa_dual_timer_channel_valid(channel)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if (channel == OPENLISA_DUAL_TIMER_CHANNEL_0) {
		regs->load0 = count;
		regs->bgload0 = count;
	} else {
		regs->load1 = count;
		regs->bgload1 = count;
	}

	return OPENLISA_OK;
}

int32_t openlisa_dual_timer_start(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel)
{
	if ((regs == NULL) || !openlisa_dual_timer_channel_valid(channel)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	*openlisa_dual_timer_control(regs, channel) |=
		OPENLISA_DUAL_TIMER_CTRL_ENABLE;

	return OPENLISA_OK;
}

int32_t openlisa_dual_timer_stop(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel)
{
	if ((regs == NULL) || !openlisa_dual_timer_channel_valid(channel)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	*openlisa_dual_timer_control(regs, channel) &=
		~OPENLISA_DUAL_TIMER_CTRL_ENABLE;

	return OPENLISA_OK;
}

uint32_t openlisa_dual_timer_get_count(
	volatile const struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel)
{
	if ((regs == NULL) || !openlisa_dual_timer_channel_valid(channel)) {
		return 0U;
	}

	return (channel == OPENLISA_DUAL_TIMER_CHANNEL_0) ?
		regs->value0 : regs->value1;
}

uint32_t openlisa_dual_timer_get_raw_status(
	volatile const struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel)
{
	if ((regs == NULL) || !openlisa_dual_timer_channel_valid(channel)) {
		return 0U;
	}

	return ((channel == OPENLISA_DUAL_TIMER_CHANNEL_0) ?
		regs->raw_status0 : regs->raw_status1) &
		OPENLISA_DUAL_TIMER_INTERRUPT_STATUS;
}

uint32_t openlisa_dual_timer_get_masked_status(
	volatile const struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel)
{
	if ((regs == NULL) || !openlisa_dual_timer_channel_valid(channel)) {
		return 0U;
	}

	return ((channel == OPENLISA_DUAL_TIMER_CHANNEL_0) ?
		regs->masked_status0 : regs->masked_status1) &
		OPENLISA_DUAL_TIMER_INTERRUPT_STATUS;
}

int32_t openlisa_dual_timer_clear_interrupt(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel)
{
	if ((regs == NULL) || !openlisa_dual_timer_channel_valid(channel)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if (channel == OPENLISA_DUAL_TIMER_CHANNEL_0) {
		regs->int_clear0 = OPENLISA_DUAL_TIMER_INTERRUPT_CLEAR;
	} else {
		regs->int_clear1 = OPENLISA_DUAL_TIMER_INTERRUPT_CLEAR;
	}

	return OPENLISA_OK;
}
