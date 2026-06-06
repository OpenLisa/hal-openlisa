/* SPDX-License-Identifier: Apache-2.0 */

#include <assert.h>
#include <stdint.h>

#include <openlisa/uart.h>

static void test_default_8n1_config(void)
{
	struct openlisa_uart_regs regs = { 0 };
	const struct openlisa_uart_config cfg = {
		.baudrate = 115200,
		.data_bits = OPENLISA_UART_DATA_BITS_8,
		.parity = OPENLISA_UART_PARITY_NONE,
		.stop_bits = OPENLISA_UART_STOP_BITS_1,
		.flow_control = OPENLISA_UART_FLOW_CONTROL_NONE,
		.use_divisor_16 = true,
	};

	assert(openlisa_uart_apply_config(&regs, &cfg) == OPENLISA_OK);
	assert((regs.ctrl & OPENLISA_UART_CTRL_DATA_BITS) != 0);
	assert((regs.ctrl & OPENLISA_UART_CTRL_PARITY_ENABLE) == 0);
	assert((regs.ctrl & OPENLISA_UART_CTRL_STOP_BITS) == 0);
	assert((regs.ctrl & OPENLISA_UART_CTRL_AUTO_FLOW_CONTROL) == 0);
	assert((regs.ctrl & OPENLISA_UART_CTRL_DIVISOR_MODE) != 0);
	assert((regs.cmd_clr & OPENLISA_UART_CMD_RX_CPU_RTS) != 0);
}

static void test_7e2_rts_cts_config(void)
{
	struct openlisa_uart_regs regs = { 0 };
	const struct openlisa_uart_config cfg = {
		.baudrate = 9600,
		.data_bits = OPENLISA_UART_DATA_BITS_7,
		.parity = OPENLISA_UART_PARITY_EVEN,
		.stop_bits = OPENLISA_UART_STOP_BITS_2,
		.flow_control = OPENLISA_UART_FLOW_CONTROL_RTS_CTS,
	};

	assert(openlisa_uart_apply_config(&regs, &cfg) == OPENLISA_OK);
	assert((regs.ctrl & OPENLISA_UART_CTRL_DATA_BITS) == 0);
	assert((regs.ctrl & OPENLISA_UART_CTRL_PARITY_ENABLE) != 0);
	assert((regs.ctrl & OPENLISA_UART_CTRL_PARITY_SELECT_MASK) ==
	       OPENLISA_UART_CTRL_PARITY_SELECT_EVEN);
	assert((regs.ctrl & OPENLISA_UART_CTRL_STOP_BITS) != 0);
	assert((regs.ctrl & OPENLISA_UART_CTRL_AUTO_FLOW_CONTROL) != 0);
	assert((regs.cmd_set & OPENLISA_UART_CMD_RX_RTS) != 0);
	assert(((regs.triggers & OPENLISA_UART_TRIGGERS_AFC_LEVEL_MASK) >>
		OPENLISA_UART_TRIGGERS_AFC_LEVEL_SHIFT) == 63);
}

static void test_invalid_config(void)
{
	struct openlisa_uart_regs regs = { 0 };
	struct openlisa_uart_config cfg = {
		.baudrate = 115200,
		.data_bits = 6,
		.parity = OPENLISA_UART_PARITY_NONE,
		.stop_bits = OPENLISA_UART_STOP_BITS_1,
		.flow_control = OPENLISA_UART_FLOW_CONTROL_NONE,
	};

	assert(openlisa_uart_apply_config(&regs, &cfg) ==
	       OPENLISA_ERROR_UNSUPPORTED);
	cfg.data_bits = OPENLISA_UART_DATA_BITS_8;
	cfg.parity = 99;
	assert(openlisa_uart_apply_config(&regs, &cfg) ==
	       OPENLISA_ERROR_UNSUPPORTED);
}

static void test_poll_io(void)
{
	struct openlisa_uart_regs regs = { 0 };
	uint8_t byte = 0;

	assert(openlisa_uart_poll_in(&regs, &byte) == OPENLISA_ERROR_BUSY);

	regs.status = 1U << OPENLISA_UART_STATUS_RX_FIFO_LEVEL_SHIFT;
	regs.rxtx_buffer = 0xa5;
	assert(openlisa_uart_poll_in(&regs, &byte) == OPENLISA_OK);
	assert(byte == 0xa5);

	regs.status = 0;
	assert(openlisa_uart_poll_out(&regs, 0x5a, 0) ==
	       OPENLISA_ERROR_TIMEOUT);

	regs.status = 1U << OPENLISA_UART_STATUS_TX_FIFO_SPACE_SHIFT;
	assert(openlisa_uart_poll_out(&regs, 0x5a, 0) == OPENLISA_OK);
	assert((regs.rxtx_buffer & 0xff) == 0x5a);
}

static void test_divider(void)
{
	struct openlisa_uart_divider div = { 0 };

	assert(openlisa_uart_compute_divider(24000000, 115200, &div) ==
	       OPENLISA_OK);
	assert(div.divisor == 16 || div.divisor == 4);
	assert(div.m >= div.n);
	assert(openlisa_uart_compute_divider(0, 115200, &div) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_uart_compute_divider(24000000, 0, &div) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_uart_compute_divider(4096, 1, &div) == OPENLISA_OK);
	assert(div.m <= 1023);
	assert(div.n <= 511);
}

static void test_clock_divider_register_encoding(void)
{
	struct openlisa_uart_clock_regs clock = {
		.cfg = 0x80000000U |
		       OPENLISA_UART_CLOCK_CFG_SOURCE_SELECT |
		       OPENLISA_UART_CLOCK_CFG_ENABLE |
		       OPENLISA_UART_CLOCK_CFG_DIV_M_MASK |
		       OPENLISA_UART_CLOCK_CFG_DIV_N_MASK,
	};
	struct openlisa_uart_divider div = {
		.m = 17,
		.n = 9,
		.divisor = 16,
	};
	uint32_t expected = 0x80000000U |
			    OPENLISA_UART_CLOCK_CFG_SOURCE_SELECT |
			    OPENLISA_UART_CLOCK_CFG_ENABLE |
			    (17U << OPENLISA_UART_CLOCK_CFG_DIV_M_SHIFT) |
			    (9U << OPENLISA_UART_CLOCK_CFG_DIV_N_SHIFT) |
			    OPENLISA_UART_CLOCK_CFG_DIV_LOAD;

	assert(openlisa_uart_apply_clock_divider(&clock, &div) == OPENLISA_OK);
	assert(clock.cfg == expected);

	clock.cfg = OPENLISA_UART_CLOCK_CFG_SOURCE_SELECT;
	expected = OPENLISA_UART_CLOCK_CFG_SOURCE_SELECT |
		   OPENLISA_UART_CLOCK_CFG_ENABLE |
		   (17U << OPENLISA_UART_CLOCK_CFG_DIV_M_SHIFT) |
		   (9U << OPENLISA_UART_CLOCK_CFG_DIV_N_SHIFT) |
		   OPENLISA_UART_CLOCK_CFG_DIV_LOAD;
	assert(openlisa_uart_apply_clock_divider(&clock, &div) == OPENLISA_OK);
	assert(clock.cfg == expected);

	div.m = 0;
	assert(openlisa_uart_apply_clock_divider(&clock, &div) ==
	       OPENLISA_ERROR_PARAMETER);
	div.m = 1024;
	assert(openlisa_uart_apply_clock_divider(&clock, &div) ==
	       OPENLISA_ERROR_PARAMETER);
	div.m = 17;
	div.n = 512;
	assert(openlisa_uart_apply_clock_divider(&clock, &div) ==
	       OPENLISA_ERROR_PARAMETER);
	div.n = 9;
	div.divisor = 8;
	assert(openlisa_uart_apply_clock_divider(&clock, &div) ==
	       OPENLISA_ERROR_UNSUPPORTED);
}

static void test_configure_baudrate_programs_clock(void)
{
	struct openlisa_uart_regs regs = { 0 };
	struct openlisa_uart_clock_regs clock = { 0 };
	struct openlisa_uart_divider div = { 0 };
	uint32_t cfg;

	assert(openlisa_uart_compute_divider(24000000, 115200, &div) ==
	       OPENLISA_OK);
	assert(openlisa_uart_configure_baudrate(&regs, &clock, 24000000,
						115200) == OPENLISA_OK);

	cfg = clock.cfg;
	assert(((cfg & OPENLISA_UART_CLOCK_CFG_DIV_M_MASK) >>
		OPENLISA_UART_CLOCK_CFG_DIV_M_SHIFT) == div.m);
	assert(((cfg & OPENLISA_UART_CLOCK_CFG_DIV_N_MASK) >>
		OPENLISA_UART_CLOCK_CFG_DIV_N_SHIFT) == div.n);
	assert((cfg & OPENLISA_UART_CLOCK_CFG_DIV_LOAD) != 0);
	assert((cfg & OPENLISA_UART_CLOCK_CFG_ENABLE) != 0);

	if (div.divisor == 16U) {
		assert((regs.ctrl & OPENLISA_UART_CTRL_DIVISOR_MODE) != 0);
	} else {
		assert((regs.ctrl & OPENLISA_UART_CTRL_DIVISOR_MODE) == 0);
	}

	assert(openlisa_uart_configure_baudrate(NULL, &clock, 24000000,
						115200) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_uart_configure_baudrate(&regs, NULL, 24000000,
						115200) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_uart_configure_baudrate(&regs, &clock, 0, 115200) ==
	       OPENLISA_ERROR_PARAMETER);
	assert(openlisa_uart_configure_baudrate(&regs, &clock, 24000000, 0) ==
	       OPENLISA_ERROR_PARAMETER);
}

int main(void)
{
	test_default_8n1_config();
	test_7e2_rts_cts_config();
	test_invalid_config();
	test_poll_io();
	test_divider();
	test_clock_divider_register_encoding();
	test_configure_baudrate_programs_clock();

	return 0;
}
