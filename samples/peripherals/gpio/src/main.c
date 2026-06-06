/* SPDX-License-Identifier: Apache-2.0 */

#include <stdbool.h>
#include <stdint.h>

#include <openlisa/hal.h>

#define OPENLISA_UART_BAUDRATE 115200U
#define OPENLISA_UART_CLOCK_HZ 24000000U
#define OPENLISA_UART_POLL_TIMEOUT_US 100000U

#define SAMPLE_BIT(pin) (1U << (pin))

#if defined(OPENLISA_BUILD_SOC_ARCS)
#define OPENLISA_SAMPLE_SOC_NAME "arcs"
#define OPENLISA_UART_BASE 0x46a00000U
#define OPENLISA_UART_CLOCK_CFG_BASE 0x46000014U
#define OPENLISA_UART_PINMUX_BASE 0x47500000U
#define OPENLISA_UART_RX_PIN 2U
#define OPENLISA_UART_TX_PIN 3U
#define OPENLISA_UART_PINMUX_FUNCTION 2U
#define OPENLISA_GPIO_SAMPLE_HAS_GPIO 1
#define OPENLISA_GPIO_BASE 0x46700000U
#define OPENLISA_GPIO_CLOCK_BASE 0x46000000U
#define OPENLISA_GPIO_PINMUX_BASE 0x47500000U
#define OPENLISA_GPIO_PIN_COUNT 32U
#define OPENLISA_GPIO_OUT_PIN 4U
#define OPENLISA_GPIO_IN_PIN 5U
#define OPENLISA_GPIO_CLOCK_GATE OPENLISA_ARCS_GPIO0_CLK_GATE
#elif defined(OPENLISA_BUILD_SOC_VENUSA)
#define OPENLISA_SAMPLE_SOC_NAME "venusa"
#define OPENLISA_UART_BASE 0x43800000U
#define OPENLISA_UART_CLOCK_CFG_BASE 0x4310001cU
#define OPENLISA_UART_PINMUX_BASE 0x44100080U
#define OPENLISA_UART_AON_PINMUX_BASE 0x45100000U
#define OPENLISA_UART_RX_PIN 4U
#define OPENLISA_UART_TX_PIN 5U
#define OPENLISA_UART_PINMUX_FUNCTION 2U
#define OPENLISA_UART_AON_PINMUX_FUNCTION 6U
#define OPENLISA_GPIO_SAMPLE_HAS_GPIO 0
#else
#error "Unsupported OpenLISA SoC"
#endif

static volatile struct openlisa_uart_regs *const uart_regs =
	(volatile struct openlisa_uart_regs *)OPENLISA_UART_BASE;
static volatile struct openlisa_uart_clock_regs *const uart_clock =
	(volatile struct openlisa_uart_clock_regs *)OPENLISA_UART_CLOCK_CFG_BASE;

static void sample_udelay(uint32_t usec)
{
	for (uint32_t i = 0; i < usec; i++) {
		for (volatile uint32_t j = 0; j < 4U; j++) {
		}
	}
}

static const struct openlisa_platform_ops sample_platform_ops = {
	.udelay = sample_udelay,
};

static void console_putc(char c)
{
	if (c == '\n') {
		(void)openlisa_uart_poll_out(uart_regs, '\r',
					     OPENLISA_UART_POLL_TIMEOUT_US);
	}

	(void)openlisa_uart_poll_out(uart_regs, (uint8_t)c,
				     OPENLISA_UART_POLL_TIMEOUT_US);
}

static void console_puts(const char *text)
{
	while ((text != 0) && (*text != '\0')) {
		console_putc(*text);
		text++;
	}
}

static void console_put_uint(uint32_t value)
{
	char digits[10];
	uint32_t count = 0;

	if (value == 0U) {
		console_putc('0');
		return;
	}

	while (value != 0U) {
		digits[count] = (char)('0' + (value % 10U));
		value /= 10U;
		count++;
	}

	while (count > 0U) {
		count--;
		console_putc(digits[count]);
	}
}

static void update_pinmux(uintptr_t base, uint32_t pin, uint32_t function)
{
	volatile uint32_t *reg = (volatile uint32_t *)base;

	reg[pin] = (reg[pin] & ~OPENLISA_IOMUX_FUNC_MASK) |
		   (function & OPENLISA_IOMUX_FUNC_MASK);
}

static void configure_console_pinmux(void)
{
#if defined(OPENLISA_UART_AON_PINMUX_BASE)
	update_pinmux(OPENLISA_UART_AON_PINMUX_BASE, OPENLISA_UART_RX_PIN,
		      OPENLISA_UART_AON_PINMUX_FUNCTION);
	update_pinmux(OPENLISA_UART_AON_PINMUX_BASE, OPENLISA_UART_TX_PIN,
		      OPENLISA_UART_AON_PINMUX_FUNCTION);
#endif
	update_pinmux(OPENLISA_UART_PINMUX_BASE, OPENLISA_UART_RX_PIN,
		      OPENLISA_UART_PINMUX_FUNCTION);
	update_pinmux(OPENLISA_UART_PINMUX_BASE, OPENLISA_UART_TX_PIN,
		      OPENLISA_UART_PINMUX_FUNCTION);
}

static int configure_console(void)
{
	struct openlisa_uart_divider divider = { 0 };
	struct openlisa_uart_config cfg = {
		.baudrate = OPENLISA_UART_BAUDRATE,
		.data_bits = OPENLISA_UART_DATA_BITS_8,
		.parity = OPENLISA_UART_PARITY_NONE,
		.stop_bits = OPENLISA_UART_STOP_BITS_1,
		.flow_control = OPENLISA_UART_FLOW_CONTROL_NONE,
		.use_divisor_16 = false,
	};
	int32_t ret;

	openlisa_platform_set_ops(&sample_platform_ops);
	configure_console_pinmux();

	openlisa_uart_enable(uart_regs, false);
	openlisa_uart_reset_fifos(uart_regs);

	ret = openlisa_uart_compute_divider(OPENLISA_UART_CLOCK_HZ,
					    OPENLISA_UART_BAUDRATE,
					    &divider);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	ret = openlisa_uart_apply_clock_divider(uart_clock, &divider);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	cfg.use_divisor_16 = divider.divisor == 16U;
	ret = openlisa_uart_apply_config(uart_regs, &cfg);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	openlisa_uart_enable(uart_regs, true);

	return 0;
}

#if OPENLISA_GPIO_SAMPLE_HAS_GPIO
static volatile struct openlisa_gpio_regs *const gpio_regs =
	(volatile struct openlisa_gpio_regs *)OPENLISA_GPIO_BASE;
static volatile struct openlisa_clock_regs *const gpio_clock =
	(volatile struct openlisa_clock_regs *)OPENLISA_GPIO_CLOCK_BASE;
static volatile uint32_t *const gpio_pinmux =
	(volatile uint32_t *)OPENLISA_GPIO_PINMUX_BASE;

static int configure_gpio_loopback(void)
{
	const struct openlisa_gpio_config out_cfg = {
		.direction = OPENLISA_GPIO_DIRECTION_OUTPUT,
		.pull = OPENLISA_GPIO_PULL_NONE,
		.output_init = true,
		.output_value = false,
		.debounce = false,
	};
	const struct openlisa_gpio_config in_cfg = {
		.direction = OPENLISA_GPIO_DIRECTION_INPUT,
		.pull = OPENLISA_GPIO_PULL_NONE,
		.output_init = false,
		.output_value = false,
		.debounce = false,
	};
	int32_t ret;

	ret = openlisa_clock_set_gate(gpio_clock, OPENLISA_ARCS_PERI_CLK_CFG6,
				      OPENLISA_GPIO_CLOCK_GATE, true);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	ret = openlisa_iomux_set_function(&gpio_pinmux[OPENLISA_GPIO_OUT_PIN],
					  OPENLISA_IOMUX_FUNC_GPIO);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	ret = openlisa_iomux_set_function(&gpio_pinmux[OPENLISA_GPIO_IN_PIN],
					  OPENLISA_IOMUX_FUNC_GPIO);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	ret = openlisa_iomux_set_pull(&gpio_pinmux[OPENLISA_GPIO_OUT_PIN],
				      OPENLISA_IOMUX_PULL_NONE);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	ret = openlisa_iomux_set_pull(&gpio_pinmux[OPENLISA_GPIO_IN_PIN],
				      OPENLISA_IOMUX_PULL_NONE);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	ret = openlisa_gpio_configure_pin(gpio_regs, OPENLISA_GPIO_IN_PIN,
					  OPENLISA_GPIO_PIN_COUNT, &in_cfg);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	ret = openlisa_gpio_configure_pin(gpio_regs, OPENLISA_GPIO_OUT_PIN,
					  OPENLISA_GPIO_PIN_COUNT, &out_cfg);
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}

	openlisa_gpio_disable_interrupts(gpio_regs, SAMPLE_BIT(OPENLISA_GPIO_IN_PIN));
	openlisa_gpio_clear_interrupts(gpio_regs, SAMPLE_BIT(OPENLISA_GPIO_IN_PIN));

	return 0;
}

static bool input_is_high(void)
{
	return (openlisa_gpio_port_get_raw(gpio_regs) &
		SAMPLE_BIT(OPENLISA_GPIO_IN_PIN)) != 0U;
}

static int expect_input(bool high)
{
	bool actual = input_is_high();

	if (actual != high) {
		console_puts("GPIO FAIL: expected input ");
		console_puts(high ? "high" : "low");
		console_puts(", got ");
		console_puts(actual ? "high" : "low");
		console_puts("\n");
		return -1;
	}

	return 0;
}

static int run_loopback_cycle(uint32_t cycle)
{
	int32_t ret;

	ret = openlisa_gpio_port_clear_bits_raw(
		gpio_regs, SAMPLE_BIT(OPENLISA_GPIO_OUT_PIN));
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}
	sample_udelay(2000U);
	if (expect_input(false) != 0) {
		return -1;
	}

	ret = openlisa_gpio_port_set_bits_raw(
		gpio_regs, SAMPLE_BIT(OPENLISA_GPIO_OUT_PIN));
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}
	sample_udelay(2000U);
	if (expect_input(true) != 0) {
		return -1;
	}

	ret = openlisa_gpio_port_clear_bits_raw(
		gpio_regs, SAMPLE_BIT(OPENLISA_GPIO_OUT_PIN));
	if (ret != OPENLISA_OK) {
		return (int)ret;
	}
	sample_udelay(2000U);
	if (expect_input(false) != 0) {
		return -1;
	}

	console_puts("GPIO PASS: cycle=");
	console_put_uint(cycle);
	console_puts("\n");

	return 0;
}
#endif

int main(void)
{
	int ret = configure_console();

	if (ret != 0) {
		for (;;) {
			__asm__ volatile("wfi");
		}
	}

	console_puts("OpenLISA GPIO sample: ");
	console_puts(OPENLISA_SAMPLE_SOC_NAME);
	console_puts("\n");

#if OPENLISA_GPIO_SAMPLE_HAS_GPIO
	console_puts("Connect PA4 output to PA5 input\n");

	ret = configure_gpio_loopback();
	if (ret != 0) {
		console_puts("GPIO init failed\n");
		for (;;) {
			__asm__ volatile("wfi");
		}
	}

	for (uint32_t cycle = 0; cycle < 3U; cycle++) {
		ret = run_loopback_cycle(cycle);
		if (ret != 0) {
			console_puts("GPIO sample failed\n");
			for (;;) {
				__asm__ volatile("wfi");
			}
		}
	}

	console_puts("GPIO sample complete\n");

	for (;;) {
		(void)openlisa_gpio_port_toggle_bits(
			gpio_regs, SAMPLE_BIT(OPENLISA_GPIO_OUT_PIN));
		sample_udelay(500000U);
	}
#else
	console_puts("GPIO sample is not mapped for this SoC yet\n");
	for (;;) {
		__asm__ volatile("wfi");
	}
#endif
}
