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
		.status = OPENLISA_WDT_STATUS_INTERRUPT_EXPIRED,
	};

	assert(openlisa_wdt_disable(&regs) == OPENLISA_OK);
	assert(regs.wren == OPENLISA_WDT_WRITE_ENABLE_KEY);
	assert(regs.ctrl == 0);
	assert(!openlisa_wdt_is_enabled(&regs));

	assert(openlisa_wdt_get_status(&regs) ==
	       OPENLISA_WDT_STATUS_INTERRUPT_EXPIRED);
	assert(openlisa_wdt_get_status(NULL) == 0U);

	assert(openlisa_wdt_refresh(&regs) == OPENLISA_OK);
	assert(regs.wren == OPENLISA_WDT_WRITE_ENABLE_KEY);
	assert(regs.restart == OPENLISA_WDT_RESTART_KEY);

	assert(openlisa_wdt_disable(NULL) == OPENLISA_ERROR_PARAMETER);
	assert(openlisa_wdt_refresh(NULL) == OPENLISA_ERROR_PARAMETER);
	assert(!openlisa_wdt_is_enabled(NULL));
}

static void test_wdt_configure_and_enable(void)
{
	struct openlisa_wdt_regs regs = { 0 };
	struct openlisa_wdt_config cfg = {
		.clock_source = OPENLISA_WDT_CLOCK_APB,
		.interrupt_time = OPENLISA_WDT_INTERRUPT_TIME_2_25,
		.reset_time = OPENLISA_WDT_RESET_TIME_2_14,
		.interrupt_enable = true,
		.reset_enable = true,
	};
	uint32_t expected_ctrl = OPENLISA_WDT_CTRL_CLOCK_APB |
				 OPENLISA_WDT_CTRL_INTERRUPT_ENABLE |
				 OPENLISA_WDT_CTRL_RESET_ENABLE |
				 (OPENLISA_WDT_INTERRUPT_TIME_2_25 <<
				  OPENLISA_WDT_CTRL_INTERRUPT_TIME_SHIFT) |
				 (OPENLISA_WDT_RESET_TIME_2_14 <<
				  OPENLISA_WDT_CTRL_RESET_TIME_SHIFT);

	assert(openlisa_wdt_configure(&regs, &cfg) == OPENLISA_OK);
	assert(regs.wren == OPENLISA_WDT_WRITE_ENABLE_KEY);
	assert(regs.ctrl == expected_ctrl);
	assert(!openlisa_wdt_is_enabled(&regs));

	assert(openlisa_wdt_enable(&regs) == OPENLISA_OK);
	assert(regs.wren == OPENLISA_WDT_WRITE_ENABLE_KEY);
	assert(regs.ctrl == (expected_ctrl | OPENLISA_WDT_CTRL_ENABLE));
	assert(openlisa_wdt_is_enabled(&regs));

	assert(openlisa_wdt_configure(NULL, &cfg) == OPENLISA_ERROR_PARAMETER);
	assert(openlisa_wdt_configure(&regs, NULL) == OPENLISA_ERROR_PARAMETER);
	assert(openlisa_wdt_enable(NULL) == OPENLISA_ERROR_PARAMETER);
}

static void test_wdt_time_selection(void)
{
	enum openlisa_wdt_interrupt_time int_time;
	enum openlisa_wdt_reset_time reset_time;

	assert(openlisa_wdt_interrupt_time_exponent(
		       OPENLISA_WDT_INTERRUPT_TIME_2_6) == 6U);
	assert(openlisa_wdt_interrupt_time_exponent(
		       OPENLISA_WDT_INTERRUPT_TIME_2_31) == 31U);
	assert(openlisa_wdt_interrupt_time_exponent(16) == 0U);
	assert(openlisa_wdt_reset_time_exponent(
		       OPENLISA_WDT_RESET_TIME_2_7) == 7U);
	assert(openlisa_wdt_reset_time_exponent(
		       OPENLISA_WDT_RESET_TIME_2_14) == 14U);
	assert(openlisa_wdt_reset_time_exponent(8) == 0U);

	assert(openlisa_wdt_select_interrupt_time(
		       32768U, 1U, &int_time) == OPENLISA_OK);
	assert(int_time == OPENLISA_WDT_INTERRUPT_TIME_2_6);

	assert(openlisa_wdt_select_interrupt_time(
		       32768U, 1000U, &int_time) == OPENLISA_OK);
	assert(int_time == OPENLISA_WDT_INTERRUPT_TIME_2_15);

	assert(openlisa_wdt_select_reset_time(
		       32768U, 1U, &reset_time) == OPENLISA_OK);
	assert(reset_time == OPENLISA_WDT_RESET_TIME_2_7);

	assert(openlisa_wdt_select_reset_time(
		       32768U, 500U, &reset_time) == OPENLISA_OK);
	assert(reset_time == OPENLISA_WDT_RESET_TIME_2_14);

	assert(openlisa_wdt_select_interrupt_time(0U, 1U, &int_time) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_wdt_select_interrupt_time(32768U, 0U, &int_time) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_wdt_select_interrupt_time(32768U, 1U, NULL) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_wdt_select_reset_time(32768U, 1000U, &reset_time) ==
	       OPENLISA_ERROR_UNSUPPORTED);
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
	test_wdt_configure_and_enable();
	test_wdt_time_selection();
	test_aon_wdt_disable_when_unprotected_and_stopped();
	test_aon_wdt_timeout_paths();

	return 0;
}
