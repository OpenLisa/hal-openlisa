/* SPDX-License-Identifier: Apache-2.0 */

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>

#define OPENLISA_UART_NODE DT_NODELABEL(openlisa_uart0)
#define OPENLISA_UART_NO_CLOCK_NODE DT_NODELABEL(openlisa_uart1)

BUILD_ASSERT(DT_NODE_HAS_STATUS(OPENLISA_UART_NODE, okay));
BUILD_ASSERT(DT_NODE_HAS_COMPAT(OPENLISA_UART_NODE, listenai_openlisa_uart));
BUILD_ASSERT(DT_NODE_HAS_STATUS(OPENLISA_UART_NO_CLOCK_NODE, okay));
BUILD_ASSERT(DT_NODE_HAS_COMPAT(OPENLISA_UART_NO_CLOCK_NODE,
				listenai_openlisa_uart));

int main(void)
{
	const struct device *const uart = DEVICE_DT_GET(OPENLISA_UART_NODE);
	struct uart_config cfg;

	if (!device_is_ready(uart)) {
		return 1;
	}

	if (uart_config_get(uart, &cfg) != 0) {
		return 1;
	}

	return (cfg.baudrate == 115200U) ? 0 : 1;
}
