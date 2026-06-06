/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/watchdog.h>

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

int32_t openlisa_wdt_disable(volatile struct openlisa_wdt_regs *regs)
{
	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	regs->wren = OPENLISA_WDT_WRITE_ENABLE_KEY;
	regs->ctrl = 0U;

	return OPENLISA_OK;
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
