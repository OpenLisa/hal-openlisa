/* SPDX-License-Identifier: Apache-2.0 */

#include <assert.h>
#include <stddef.h>

#include <openlisa/timer.h>

static void test_systimer(void)
{
	struct openlisa_systimer_regs regs = {
		.counter = 1234U,
	};

	assert(offsetof(struct openlisa_systimer_regs, counter) == 0x00);
	assert(offsetof(struct openlisa_systimer_regs, compare) == 0x08);

	assert(openlisa_systimer_get_count(&regs) == 1234U);
	assert(openlisa_systimer_get_count(NULL) == 0U);

	assert(openlisa_systimer_set_compare(&regs, 5678U) == OPENLISA_OK);
	assert(regs.compare == 5678U);
	assert(openlisa_systimer_set_compare(NULL, 0U) ==
	       OPENLISA_ERROR_PARAMETER);
}

static void test_dual_timer_layout(void)
{
	assert(offsetof(struct openlisa_dual_timer_regs, load0) == 0x00);
	assert(offsetof(struct openlisa_dual_timer_regs, value0) == 0x04);
	assert(offsetof(struct openlisa_dual_timer_regs, control0) == 0x08);
	assert(offsetof(struct openlisa_dual_timer_regs, int_clear0) == 0x0c);
	assert(offsetof(struct openlisa_dual_timer_regs, raw_status0) == 0x10);
	assert(offsetof(struct openlisa_dual_timer_regs, masked_status0) == 0x14);
	assert(offsetof(struct openlisa_dual_timer_regs, bgload0) == 0x18);
	assert(offsetof(struct openlisa_dual_timer_regs, load1) == 0x20);
	assert(offsetof(struct openlisa_dual_timer_regs, value1) == 0x24);
	assert(offsetof(struct openlisa_dual_timer_regs, control1) == 0x28);
	assert(offsetof(struct openlisa_dual_timer_regs, int_clear1) == 0x2c);
	assert(offsetof(struct openlisa_dual_timer_regs, raw_status1) == 0x30);
	assert(offsetof(struct openlisa_dual_timer_regs, masked_status1) == 0x34);
	assert(offsetof(struct openlisa_dual_timer_regs, bgload1) == 0x38);
}

static void test_dual_timer_channel0(void)
{
	struct openlisa_dual_timer_regs regs = { 0 };
	const struct openlisa_dual_timer_config cfg = {
		.prescaler = OPENLISA_DUAL_TIMER_PRESCALE_16,
		.mode = OPENLISA_DUAL_TIMER_MODE_PERIODIC,
		.width_32bit = true,
		.interrupt_enable = true,
	};
	uint32_t expected_control = OPENLISA_DUAL_TIMER_CTRL_SIZE_32BIT |
				    (OPENLISA_DUAL_TIMER_PRESCALE_16 <<
				     OPENLISA_DUAL_TIMER_CTRL_PRESCALE_SHIFT) |
				    OPENLISA_DUAL_TIMER_CTRL_INTERRUPT_ENABLE |
				    OPENLISA_DUAL_TIMER_CTRL_PERIODIC;

	assert(openlisa_dual_timer_configure(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0, &cfg) ==
	       OPENLISA_OK);
	assert(regs.control0 == expected_control);

	assert(openlisa_dual_timer_set_period(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0, 100U) ==
	       OPENLISA_OK);
	assert(regs.load0 == 100U);
	assert(regs.bgload0 == 100U);

	assert(openlisa_dual_timer_start(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0) == OPENLISA_OK);
	assert((regs.control0 & OPENLISA_DUAL_TIMER_CTRL_ENABLE) != 0U);

	regs.value0 = 55U;
	regs.raw_status0 = 0x3U;
	regs.masked_status0 = 0x5U;
	assert(openlisa_dual_timer_get_count(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0) == 55U);
	assert(openlisa_dual_timer_get_raw_status(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0) == 1U);
	assert(openlisa_dual_timer_get_masked_status(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0) == 1U);

	assert(openlisa_dual_timer_clear_interrupt(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0) == OPENLISA_OK);
	assert(regs.int_clear0 == OPENLISA_DUAL_TIMER_INTERRUPT_CLEAR);

	assert(openlisa_dual_timer_stop(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_0) == OPENLISA_OK);
	assert((regs.control0 & OPENLISA_DUAL_TIMER_CTRL_ENABLE) == 0U);
}

static void test_dual_timer_channel1(void)
{
	struct openlisa_dual_timer_regs regs = { 0 };
	const struct openlisa_dual_timer_config cfg = {
		.prescaler = OPENLISA_DUAL_TIMER_PRESCALE_256,
		.mode = OPENLISA_DUAL_TIMER_MODE_ONE_SHOT,
		.width_32bit = false,
		.interrupt_enable = false,
	};
	uint32_t expected_control = OPENLISA_DUAL_TIMER_CTRL_ONESHOT |
				    (OPENLISA_DUAL_TIMER_PRESCALE_256 <<
				     OPENLISA_DUAL_TIMER_CTRL_PRESCALE_SHIFT);

	assert(openlisa_dual_timer_configure(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_1, &cfg) ==
	       OPENLISA_OK);
	assert(regs.control1 == expected_control);

	assert(openlisa_dual_timer_set_period(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_1, 200U) ==
	       OPENLISA_OK);
	assert(regs.load1 == 200U);
	assert(regs.bgload1 == 200U);

	regs.value1 = 33U;
	assert(openlisa_dual_timer_get_count(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_1) == 33U);

	assert(openlisa_dual_timer_clear_interrupt(
		       &regs, OPENLISA_DUAL_TIMER_CHANNEL_1) == OPENLISA_OK);
	assert(regs.int_clear1 == OPENLISA_DUAL_TIMER_INTERRUPT_CLEAR);
}

static void test_dual_timer_parameter_errors(void)
{
	struct openlisa_dual_timer_regs regs = { 0 };
	struct openlisa_dual_timer_config cfg = {
		.prescaler = OPENLISA_DUAL_TIMER_PRESCALE_1,
		.mode = OPENLISA_DUAL_TIMER_MODE_FREE_RUNNING,
	};

	assert(openlisa_dual_timer_configure(NULL,
					     OPENLISA_DUAL_TIMER_CHANNEL_0,
					     &cfg) == OPENLISA_ERROR_PARAMETER);
	assert(openlisa_dual_timer_configure(&regs,
					     OPENLISA_DUAL_TIMER_CHANNEL_0,
					     NULL) == OPENLISA_ERROR_PARAMETER);
	assert(openlisa_dual_timer_configure(&regs, 2, &cfg) ==
	       OPENLISA_ERROR_PARAMETER);

	cfg.prescaler = 3;
	assert(openlisa_dual_timer_configure(&regs,
					     OPENLISA_DUAL_TIMER_CHANNEL_0,
					     &cfg) == OPENLISA_ERROR_PARAMETER);

	assert(openlisa_dual_timer_start(&regs, 2) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_dual_timer_stop(&regs, 2) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_dual_timer_set_period(&regs, 2, 0U) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_dual_timer_clear_interrupt(&regs, 2) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_dual_timer_get_count(&regs, 2) == 0U);
	assert(openlisa_dual_timer_get_raw_status(&regs, 2) == 0U);
	assert(openlisa_dual_timer_get_masked_status(&regs, 2) == 0U);
}

int main(void)
{
	test_systimer();
	test_dual_timer_layout();
	test_dual_timer_channel0();
	test_dual_timer_channel1();
	test_dual_timer_parameter_errors();

	return 0;
}
