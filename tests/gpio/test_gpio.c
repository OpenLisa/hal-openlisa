/* SPDX-License-Identifier: Apache-2.0 */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include <openlisa/gpio.h>

static void test_register_layout(void)
{
	assert(offsetof(struct openlisa_gpio_regs, cfg) == 0x10);
	assert(offsetof(struct openlisa_gpio_regs, data_in) == 0x20);
	assert(offsetof(struct openlisa_gpio_regs, data_out) == 0x24);
	assert(offsetof(struct openlisa_gpio_regs, channel_dir) == 0x28);
	assert(offsetof(struct openlisa_gpio_regs, data_out_clear) == 0x2c);
	assert(offsetof(struct openlisa_gpio_regs, data_out_set) == 0x30);
	assert(offsetof(struct openlisa_gpio_regs, pull_enable) == 0x40);
	assert(offsetof(struct openlisa_gpio_regs, pull_type) == 0x44);
	assert(offsetof(struct openlisa_gpio_regs, intr_enable) == 0x50);
	assert(offsetof(struct openlisa_gpio_regs, intr_mode[0]) == 0x54);
	assert(offsetof(struct openlisa_gpio_regs, intr_status) == 0x64);
	assert(offsetof(struct openlisa_gpio_regs, debounce_enable) == 0x70);
	assert(offsetof(struct openlisa_gpio_regs, debounce_ctrl) == 0x74);
}

static void test_pin_masks(void)
{
	uint32_t mask = 0;

	assert(openlisa_gpio_pin_mask_from_count(0) == 0);
	assert(openlisa_gpio_pin_mask_from_count(1) == 0x1);
	assert(openlisa_gpio_pin_mask_from_count(10) == 0x3ff);
	assert(openlisa_gpio_pin_mask_from_count(32) == UINT32_MAX);

	assert(openlisa_gpio_pin_mask(3, 32, &mask) == OPENLISA_OK);
	assert(mask == 0x8);
	assert(openlisa_gpio_pin_mask(10, 10, &mask) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_pin_mask(0, 0, &mask) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_pin_mask(0, 33, &mask) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_pin_mask(0, 32, NULL) ==
	       OPENLISA_ERROR_PARAMETER);
}

static void test_direction_and_pull(void)
{
	struct openlisa_gpio_regs regs = {
		.channel_dir = 0xffff0000U,
		.pull_enable = 0xff,
		.pull_type = 0xff,
	};

	assert(openlisa_gpio_set_direction(&regs, 0x5,
					   OPENLISA_GPIO_DIRECTION_OUTPUT) ==
	       OPENLISA_OK);
	assert((regs.channel_dir & 0x5) == 0x5);

	assert(openlisa_gpio_set_direction(&regs, 0x1,
					   OPENLISA_GPIO_DIRECTION_INPUT) ==
	       OPENLISA_OK);
	assert((regs.channel_dir & 0x1) == 0);
	assert(openlisa_gpio_set_direction(&regs, 0x1, 99) ==
	       OPENLISA_ERROR_UNSUPPORTED);

	assert(openlisa_gpio_set_pull(&regs, 0x2, OPENLISA_GPIO_PULL_UP) ==
	       OPENLISA_OK);
	assert((regs.pull_enable & 0x2) != 0);
	assert((regs.pull_type & 0x2) == 0);

	assert(openlisa_gpio_set_pull(&regs, 0x4, OPENLISA_GPIO_PULL_DOWN) ==
	       OPENLISA_OK);
	assert((regs.pull_enable & 0x4) != 0);
	assert((regs.pull_type & 0x4) != 0);

	assert(openlisa_gpio_set_pull(&regs, 0x4, OPENLISA_GPIO_PULL_NONE) ==
	       OPENLISA_OK);
	assert((regs.pull_enable & 0x4) == 0);
	assert(openlisa_gpio_set_pull(&regs, 0x1, 99) ==
	       OPENLISA_ERROR_UNSUPPORTED);
}

static void test_configure_pin(void)
{
	struct openlisa_gpio_regs regs = { 0 };
	const struct openlisa_gpio_config cfg = {
		.direction = OPENLISA_GPIO_DIRECTION_OUTPUT,
		.pull = OPENLISA_GPIO_PULL_DOWN,
		.output_init = true,
		.output_value = true,
		.debounce = true,
	};

	assert(openlisa_gpio_configure_pin(&regs, 4, 32, &cfg) == OPENLISA_OK);
	assert(regs.data_out_set == 0x10);
	assert((regs.channel_dir & 0x10) != 0);
	assert((regs.pull_enable & 0x10) != 0);
	assert((regs.pull_type & 0x10) != 0);
	assert((regs.debounce_enable & 0x10) != 0);
	assert(openlisa_gpio_configure_pin(&regs, 32, 32, &cfg) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_configure_pin(NULL, 0, 32, &cfg) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_configure_pin(&regs, 0, 32, NULL) ==
	       OPENLISA_ERROR_PARAMETER);
}

static void test_port_io(void)
{
	struct openlisa_gpio_regs regs = {
		.data_in = 0xa5,
		.data_out = 0x55,
	};

	assert(openlisa_gpio_port_get_raw(&regs) == 0xa5);
	assert(openlisa_gpio_port_get_output(&regs) == 0x55);

	assert(openlisa_gpio_port_set_masked_raw(&regs, 0xf0, 0xa0) ==
	       OPENLISA_OK);
	assert(regs.data_out == 0xa5);

	assert(openlisa_gpio_port_set_bits_raw(&regs, 0x40) == OPENLISA_OK);
	assert(regs.data_out_set == 0x40);

	assert(openlisa_gpio_port_clear_bits_raw(&regs, 0x20) == OPENLISA_OK);
	assert(regs.data_out_clear == 0x20);

	assert(openlisa_gpio_port_toggle_bits(&regs, 0xff) == OPENLISA_OK);
	assert(regs.data_out == 0x5a);

	assert(openlisa_gpio_port_set_masked_raw(NULL, 0, 0) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_port_set_bits_raw(NULL, 0) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_port_clear_bits_raw(NULL, 0) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_port_toggle_bits(NULL, 0) ==
	       OPENLISA_ERROR_PARAMETER);
}

static void test_interrupts(void)
{
	struct openlisa_gpio_regs regs = {
		.intr_enable = UINT32_MAX,
		.intr_status = 0x1234,
	};

	assert(openlisa_gpio_configure_interrupt(
		       &regs, 9, 32, OPENLISA_GPIO_INTERRUPT_RISING_EDGE) ==
	       OPENLISA_OK);
	assert((regs.intr_enable & 0x200) != 0);
	assert(((regs.intr_mode[1] >> 4) & OPENLISA_GPIO_INTR_MODE_MASK) ==
	       OPENLISA_GPIO_INTERRUPT_RISING_EDGE);
	assert(regs.intr_status == 0x200);

	assert(openlisa_gpio_configure_interrupt(
		       &regs, 9, 32, OPENLISA_GPIO_INTERRUPT_NONE) ==
	       OPENLISA_OK);
	assert((regs.intr_enable & 0x200) == 0);
	assert(regs.intr_status == 0x200);

	assert(openlisa_gpio_configure_interrupt(&regs, 0, 32, 1) ==
	       OPENLISA_ERROR_UNSUPPORTED);
	assert(openlisa_gpio_configure_interrupt(&regs, 32, 32,
						 OPENLISA_GPIO_INTERRUPT_NONE) ==
	       OPENLISA_ERROR_PARAMETER);

	regs.intr_enable = UINT32_MAX;
	openlisa_gpio_disable_interrupts(&regs, 0x3);
	assert((regs.intr_enable & 0x3) == 0);

	regs.intr_status = 0x55;
	assert(openlisa_gpio_interrupt_status(&regs) == 0x55);
	openlisa_gpio_clear_interrupts(&regs, 0xaa);
	assert(regs.intr_status == 0xaa);
}

static void test_debounce(void)
{
	struct openlisa_gpio_regs regs = { 0 };

	assert(openlisa_gpio_set_debounce(&regs, 0x11, true) == OPENLISA_OK);
	assert(regs.debounce_enable == 0x11);
	assert(openlisa_gpio_set_debounce(&regs, 0x1, false) == OPENLISA_OK);
	assert(regs.debounce_enable == 0x10);

	assert(openlisa_gpio_set_debounce_clock(&regs, true, 3) == OPENLISA_OK);
	assert(regs.debounce_ctrl ==
	       (OPENLISA_GPIO_DEBOUNCE_CTRL_CLK_PCLK | 3U));
	assert(openlisa_gpio_set_debounce_clock(&regs, false, 5) == OPENLISA_OK);
	assert(regs.debounce_ctrl == 5);

	assert(openlisa_gpio_set_debounce(NULL, 0, true) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_gpio_set_debounce_clock(NULL, true, 0) ==
	       OPENLISA_ERROR_PARAMETER);
}

int main(void)
{
	test_register_layout();
	test_pin_masks();
	test_direction_and_pull();
	test_configure_pin();
	test_port_io();
	test_interrupts();
	test_debounce();

	return 0;
}
