/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#define LOOPBACK_NODE DT_PATH(openlisa_gpio_loopback)

#if !DT_NODE_EXISTS(LOOPBACK_NODE)
#error "Missing /openlisa-gpio-loopback node"
#endif

static const struct gpio_dt_spec output =
	GPIO_DT_SPEC_GET(LOOPBACK_NODE, out_gpios);
static const struct gpio_dt_spec input =
	GPIO_DT_SPEC_GET(LOOPBACK_NODE, in_gpios);

static struct gpio_callback input_callback;
static volatile uint32_t input_irq_count;

static void input_irq_handler(const struct device *port,
			      struct gpio_callback *callback,
			      gpio_port_pins_t pins)
{
	ARG_UNUSED(port);
	ARG_UNUSED(callback);

	if ((pins & BIT(input.pin)) != 0U) {
		input_irq_count++;
	}
}

static int expect_input_value(int expected)
{
	int value = gpio_pin_get_dt(&input);

	if (value < 0) {
		printk("GPIO LOOPBACK FAIL: input read error %d\n", value);
		return value;
	}

	if (value != expected) {
		printk("GPIO LOOPBACK FAIL: expected input=%d got=%d\n",
		       expected, value);
		return -EIO;
	}

	return 0;
}

static int run_loopback_cycle(void)
{
	uint32_t irq_before;
	int ret;

	ret = gpio_pin_set_dt(&output, 0);
	if (ret < 0) {
		printk("GPIO LOOPBACK FAIL: drive low error %d\n", ret);
		return ret;
	}
	k_msleep(2);

	ret = expect_input_value(0);
	if (ret < 0) {
		return ret;
	}

	irq_before = input_irq_count;

	ret = gpio_pin_set_dt(&output, 1);
	if (ret < 0) {
		printk("GPIO LOOPBACK FAIL: drive high error %d\n", ret);
		return ret;
	}
	k_msleep(10);

	ret = expect_input_value(1);
	if (ret < 0) {
		return ret;
	}

	if (input_irq_count == irq_before) {
		printk("GPIO LOOPBACK FAIL: rising edge interrupt missing\n");
		return -EIO;
	}

	ret = gpio_pin_set_dt(&output, 0);
	if (ret < 0) {
		printk("GPIO LOOPBACK FAIL: final drive low error %d\n", ret);
		return ret;
	}
	k_msleep(2);

	return expect_input_value(0);
}

int main(void)
{
	uint32_t cycle = 0;
	int ret;

	printk("OpenLISA GPIO loopback smoke test\n");
	printk("Connect output %s pin %u to input %s pin %u\n",
	       output.port->name, output.pin, input.port->name, input.pin);

	if (!gpio_is_ready_dt(&output) || !gpio_is_ready_dt(&input)) {
		printk("GPIO LOOPBACK FAIL: GPIO device is not ready\n");
		return 0;
	}

	ret = gpio_pin_configure_dt(&output, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		printk("GPIO LOOPBACK FAIL: output configure error %d\n", ret);
		return 0;
	}

	ret = gpio_pin_configure_dt(&input, GPIO_INPUT | GPIO_PULL_DOWN);
	if (ret < 0) {
		printk("GPIO LOOPBACK FAIL: input configure error %d\n", ret);
		return 0;
	}

	gpio_init_callback(&input_callback, input_irq_handler, BIT(input.pin));
	ret = gpio_add_callback(input.port, &input_callback);
	if (ret < 0) {
		printk("GPIO LOOPBACK FAIL: add callback error %d\n", ret);
		return 0;
	}

	ret = gpio_pin_interrupt_configure_dt(&input, GPIO_INT_EDGE_RISING);
	if (ret < 0) {
		printk("GPIO LOOPBACK FAIL: interrupt configure error %d\n", ret);
		return 0;
	}

	while (true) {
		ret = run_loopback_cycle();
		if (ret == 0) {
			printk("GPIO LOOPBACK PASS: cycle=%u irq_count=%u\n",
			       cycle, input_irq_count);
		}

		cycle++;
		k_sleep(K_SECONDS(1));
	}
}
