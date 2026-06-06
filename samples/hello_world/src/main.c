/* SPDX-License-Identifier: Apache-2.0 */

#include <stddef.h>
#include <stdint.h>

#include <openlisa/hal.h>

#define OPENLISA_UART_BAUDRATE 115200U
#define OPENLISA_UART_CLOCK_HZ 24000000U
#define OPENLISA_UART_POLL_TIMEOUT_US 100000U

#if defined(OPENLISA_BUILD_SOC_ARCS)
#define OPENLISA_SAMPLE_SOC_NAME "arcs"
#define OPENLISA_UART_BASE 0x46a00000U
#define OPENLISA_UART_CLOCK_CFG_BASE 0x46000014U
#define OPENLISA_UART_PINMUX_BASE 0x47500000U
#define OPENLISA_UART_RX_PIN 2U
#define OPENLISA_UART_TX_PIN 3U
#define OPENLISA_UART_PINMUX_FUNCTION 2U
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

static void update_pinmux(uintptr_t base, uint32_t pin, uint32_t function)
{
	volatile uint32_t *reg = (volatile uint32_t *)base;

	reg[pin] = (reg[pin] & ~0x1fU) | function;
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
	while ((text != NULL) && (*text != '\0')) {
		console_putc(*text);
		text++;
	}
}

int main(void)
{
	int ret = configure_console();

	if (ret == 0) {
		console_puts("Hello World! openlisa/");
		console_puts(OPENLISA_SAMPLE_SOC_NAME);
		console_puts("\n");
	} else {
		console_puts("OpenLISA hello_world UART init failed\n");
	}

	for (;;) {
		__asm__ volatile("wfi");
	}
}
