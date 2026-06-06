/* SPDX-License-Identifier: Apache-2.0 */

#include <assert.h>
#include <stddef.h>

#include <openlisa/watchdog.h>

static void test_register_layout(void)
{
	assert(offsetof(struct openlisa_wdt_regs, ctrl) == 0x10);
	assert(offsetof(struct openlisa_wdt_regs, restart) == 0x14);
	assert(offsetof(struct openlisa_wdt_regs, wren) == 0x18);
	assert(offsetof(struct openlisa_wdt_regs, status) == 0x1c);

	assert(offsetof(struct openlisa_aon_wdt_regs, ctrl) == 0x00);
	assert(offsetof(struct openlisa_aon_wdt_regs, stop_protect) == 0x04);
	assert(offsetof(struct openlisa_aon_wdt_regs, irq_clear) == 0x14);
	assert(offsetof(struct openlisa_aon_wdt_regs, irq_cause) == 0x18);
}

static void test_wdt_disable_and_refresh(void)
{
	struct openlisa_wdt_regs regs = {
		.ctrl = OPENLISA_WDT_CTRL_ENABLE | 0x30,
	};

	assert(openlisa_wdt_disable(&regs) == OPENLISA_OK);
	assert(regs.wren == OPENLISA_WDT_WRITE_ENABLE_KEY);
	assert(regs.ctrl == 0);

	assert(openlisa_wdt_refresh(&regs) == OPENLISA_OK);
	assert(regs.wren == OPENLISA_WDT_WRITE_ENABLE_KEY);
	assert(regs.restart == OPENLISA_WDT_RESTART_KEY);

	assert(openlisa_wdt_disable(NULL) == OPENLISA_ERROR_PARAMETER);
	assert(openlisa_wdt_refresh(NULL) == OPENLISA_ERROR_PARAMETER);
}

static void test_aon_wdt_disable_when_unprotected_and_stopped(void)
{
	struct openlisa_aon_wdt_regs regs = { 0 };

	assert(openlisa_aon_wdt_disable(&regs, 1) == OPENLISA_OK);
	assert(regs.irq_clear == OPENLISA_AON_WDT_IRQ_CLEAR);
	assert(regs.stop_protect == OPENLISA_AON_WDT_STOP_PROTECT_LOCK);
	assert((regs.ctrl & OPENLISA_AON_WDT_CTRL_STOP) != 0);
}

static void test_aon_wdt_timeout_paths(void)
{
	struct openlisa_aon_wdt_regs protected_regs = {
		.ctrl = OPENLISA_AON_WDT_CTRL_STOP_PROTECTED,
	};
	struct openlisa_aon_wdt_regs running_regs = {
		.ctrl = OPENLISA_AON_WDT_CTRL_ENABLED,
	};

	assert(openlisa_aon_wdt_disable(&protected_regs, 0) ==
	       OPENLISA_ERROR_TIMEOUT);
	assert(protected_regs.stop_protect ==
	       OPENLISA_AON_WDT_STOP_PROTECT_RELEASE);

	assert(openlisa_aon_wdt_disable(&running_regs, 0) ==
	       OPENLISA_ERROR_TIMEOUT);
	assert((running_regs.ctrl & OPENLISA_AON_WDT_CTRL_STOP) != 0);

	assert(openlisa_aon_wdt_disable(NULL, 0) == OPENLISA_ERROR_PARAMETER);
}

int main(void)
{
	test_register_layout();
	test_wdt_disable_and_refresh();
	test_aon_wdt_disable_when_unprotected_and_stopped();
	test_aon_wdt_timeout_paths();

	return 0;
}
