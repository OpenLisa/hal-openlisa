/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/watchdog.h>

static const uint8_t openlisa_wdt_interrupt_exponents[] = {
	6U, 8U, 10U, 11U, 12U, 13U, 14U, 15U,
	17U, 19U, 21U, 23U, 25U, 27U, 29U, 31U,
};

static uint64_t openlisa_wdt_timeout_cycles(uint32_t clock_hz,
					    uint32_t timeout_ms)
{
	uint64_t cycles = (uint64_t)clock_hz * timeout_ms;

	return (cycles + 999U) / 1000U;
}

static int32_t openlisa_aon_wdt_release_stop_protect(
	volatile struct openlisa_aon_wdt_regs *regs,
	uint32_t timeout)
{
	do {
		regs->stop_protect = OPENLISA_AON_WDT_STOP_PROTECT_RELEASE;
		if ((regs->ctrl & OPENLISA_AON_WDT_CTRL_STOP_PROTECTED) == 0U) {
			return OPENLISA_OK;
		}
	} while (timeout-- > 0U);

	return OPENLISA_ERROR_TIMEOUT;
}

static int32_t openlisa_aon_wdt_wait_stopped(
	volatile struct openlisa_aon_wdt_regs *regs,
	uint32_t timeout)
{
	while ((regs->ctrl & OPENLISA_AON_WDT_CTRL_ENABLED) != 0U) {
		if (timeout-- == 0U) {
			return OPENLISA_ERROR_TIMEOUT;
		}
	}

	return OPENLISA_OK;
}

static int32_t openlisa_wdt_apply_config(
	volatile struct openlisa_wdt_regs *regs,
	uint32_t control)
{
	regs->wren = OPENLISA_WDT_WRITE_ENABLE_KEY;
	regs->ctrl = control;

	return OPENLISA_OK;
}

int32_t openlisa_wdt_disable(volatile struct openlisa_wdt_regs *regs)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->wren = OPENLISA_WDT_WRITE_ENABLE_KEY;
	regs->ctrl = 0U;

	return OPENLISA_OK;
}

int32_t openlisa_wdt_configure(volatile struct openlisa_wdt_regs *regs,
			       const struct openlisa_wdt_config *config)
{
	uint32_t control = 0U;

	if ((regs == NULL) || (config == NULL)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if ((uint32_t)config->clock_source > OPENLISA_WDT_CLOCK_APB ||
	    (uint32_t)config->interrupt_time >
		    OPENLISA_WDT_INTERRUPT_TIME_2_31 ||
	    (uint32_t)config->reset_time > OPENLISA_WDT_RESET_TIME_2_14) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if (config->clock_source == OPENLISA_WDT_CLOCK_APB) {
		control |= OPENLISA_WDT_CTRL_CLOCK_APB;
	}

	control |= ((uint32_t)config->interrupt_time <<
		    OPENLISA_WDT_CTRL_INTERRUPT_TIME_SHIFT) &
		   OPENLISA_WDT_CTRL_INTERRUPT_TIME_MASK;
	control |= ((uint32_t)config->reset_time <<
		    OPENLISA_WDT_CTRL_RESET_TIME_SHIFT) &
		   OPENLISA_WDT_CTRL_RESET_TIME_MASK;

	if (config->interrupt_enable) {
		control |= OPENLISA_WDT_CTRL_INTERRUPT_ENABLE;
	}

	if (config->reset_enable) {
		control |= OPENLISA_WDT_CTRL_RESET_ENABLE;
	}

	return openlisa_wdt_apply_config(regs, control);
}

int32_t openlisa_wdt_enable(volatile struct openlisa_wdt_regs *regs)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	return openlisa_wdt_apply_config(regs,
					 regs->ctrl | OPENLISA_WDT_CTRL_ENABLE);
}

int32_t openlisa_wdt_refresh(volatile struct openlisa_wdt_regs *regs)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->wren = OPENLISA_WDT_WRITE_ENABLE_KEY;
	regs->restart = OPENLISA_WDT_RESTART_KEY;

	return OPENLISA_OK;
}

bool openlisa_wdt_is_enabled(volatile const struct openlisa_wdt_regs *regs)
{
	if (regs == NULL) {
		return false;
	}

	return (regs->ctrl & OPENLISA_WDT_CTRL_ENABLE) != 0U;
}

uint32_t openlisa_wdt_get_status(volatile const struct openlisa_wdt_regs *regs)
{
	if (regs == NULL) {
		return 0U;
	}

	return regs->status;
}

uint32_t openlisa_wdt_interrupt_time_exponent(
	enum openlisa_wdt_interrupt_time value)
{
	if ((uint32_t)value > OPENLISA_WDT_INTERRUPT_TIME_2_31) {
		return 0U;
	}

	return openlisa_wdt_interrupt_exponents[value];
}

uint32_t openlisa_wdt_reset_time_exponent(enum openlisa_wdt_reset_time value)
{
	if ((uint32_t)value > OPENLISA_WDT_RESET_TIME_2_14) {
		return 0U;
	}

	return 7U + (uint32_t)value;
}

int32_t openlisa_wdt_select_interrupt_time(
	uint32_t clock_hz, uint32_t timeout_ms,
	enum openlisa_wdt_interrupt_time *value)
{
	uint64_t cycles;

	if ((clock_hz == 0U) || (timeout_ms == 0U) || (value == NULL)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	cycles = openlisa_wdt_timeout_cycles(clock_hz, timeout_ms);

	for (uint32_t i = 0U; i <= OPENLISA_WDT_INTERRUPT_TIME_2_31; i++) {
		if (cycles <= (1ULL << openlisa_wdt_interrupt_exponents[i])) {
			*value = (enum openlisa_wdt_interrupt_time)i;
			return OPENLISA_OK;
		}
	}

	return OPENLISA_ERROR_UNSUPPORTED;
}

int32_t openlisa_wdt_select_reset_time(
	uint32_t clock_hz, uint32_t timeout_ms,
	enum openlisa_wdt_reset_time *value)
{
	uint64_t cycles;

	if ((clock_hz == 0U) || (timeout_ms == 0U) || (value == NULL)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	cycles = openlisa_wdt_timeout_cycles(clock_hz, timeout_ms);

	for (uint32_t i = 0U; i <= OPENLISA_WDT_RESET_TIME_2_14; i++) {
		if (cycles <= (1ULL << (7U + i))) {
			*value = (enum openlisa_wdt_reset_time)i;
			return OPENLISA_OK;
		}
	}

	return OPENLISA_ERROR_UNSUPPORTED;
}

int32_t openlisa_aon_wdt_disable(volatile struct openlisa_aon_wdt_regs *regs,
				 uint32_t timeout)
{
	int32_t ret;

	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->irq_clear = OPENLISA_AON_WDT_IRQ_CLEAR;

	ret = openlisa_aon_wdt_release_stop_protect(regs, timeout);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	regs->ctrl |= OPENLISA_AON_WDT_CTRL_STOP;

	ret = openlisa_aon_wdt_wait_stopped(regs, timeout);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	regs->stop_protect = OPENLISA_AON_WDT_STOP_PROTECT_LOCK;

	return OPENLISA_OK;
}
