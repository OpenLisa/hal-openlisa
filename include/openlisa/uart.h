/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_UART_H
#define OPENLISA_UART_H

#include <stdbool.h>
#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_UART_CTRL_ENABLE (1U << 0)
#define OPENLISA_UART_CTRL_DATA_BITS (1U << 1)
#define OPENLISA_UART_CTRL_STOP_BITS (1U << 2)
#define OPENLISA_UART_CTRL_PARITY_ENABLE (1U << 3)
#define OPENLISA_UART_CTRL_PARITY_SELECT_SHIFT 4
#define OPENLISA_UART_CTRL_PARITY_SELECT_MASK (3U << OPENLISA_UART_CTRL_PARITY_SELECT_SHIFT)
#define OPENLISA_UART_CTRL_PARITY_SELECT_ODD (0U << OPENLISA_UART_CTRL_PARITY_SELECT_SHIFT)
#define OPENLISA_UART_CTRL_PARITY_SELECT_EVEN (1U << OPENLISA_UART_CTRL_PARITY_SELECT_SHIFT)
#define OPENLISA_UART_CTRL_DIVISOR_MODE (1U << 20)
#define OPENLISA_UART_CTRL_DMA_MODE (1U << 22)
#define OPENLISA_UART_CTRL_AUTO_FLOW_CONTROL (1U << 23)

#define OPENLISA_UART_STATUS_RX_FIFO_LEVEL_SHIFT 0
#define OPENLISA_UART_STATUS_RX_FIFO_LEVEL_MASK (0x7fU << OPENLISA_UART_STATUS_RX_FIFO_LEVEL_SHIFT)
#define OPENLISA_UART_STATUS_TX_FIFO_SPACE_SHIFT 8
#define OPENLISA_UART_STATUS_TX_FIFO_SPACE_MASK (0x1fU << OPENLISA_UART_STATUS_TX_FIFO_SPACE_SHIFT)
#define OPENLISA_UART_STATUS_TX_ACTIVE (1U << 14)
#define OPENLISA_UART_STATUS_RX_ACTIVE (1U << 15)
#define OPENLISA_UART_STATUS_RX_OVERFLOW_ERR (1U << 16)
#define OPENLISA_UART_STATUS_TX_OVERFLOW_ERR (1U << 17)
#define OPENLISA_UART_STATUS_RX_PARITY_ERR (1U << 18)
#define OPENLISA_UART_STATUS_RX_FRAMING_ERR (1U << 19)
#define OPENLISA_UART_STATUS_RX_BREAK_INT (1U << 20)

#define OPENLISA_UART_IRQ_RX_DATA_AVAILABLE (1U << 1)
#define OPENLISA_UART_IRQ_TX_DATA_NEEDED (1U << 2)
#define OPENLISA_UART_IRQ_RX_TIMEOUT (1U << 3)
#define OPENLISA_UART_IRQ_RX_LINE_ERR (1U << 4)

#define OPENLISA_UART_TRIGGERS_RX_TRIGGER_SHIFT 0
#define OPENLISA_UART_TRIGGERS_RX_TRIGGER_MASK (0x3fU << OPENLISA_UART_TRIGGERS_RX_TRIGGER_SHIFT)
#define OPENLISA_UART_TRIGGERS_TX_TRIGGER_SHIFT 8
#define OPENLISA_UART_TRIGGERS_TX_TRIGGER_MASK (0xfU << OPENLISA_UART_TRIGGERS_TX_TRIGGER_SHIFT)
#define OPENLISA_UART_TRIGGERS_AFC_LEVEL_SHIFT 16
#define OPENLISA_UART_TRIGGERS_AFC_LEVEL_MASK (0x3fU << OPENLISA_UART_TRIGGERS_AFC_LEVEL_SHIFT)

#define OPENLISA_UART_CMD_RX_RTS (1U << 5)
#define OPENLISA_UART_CMD_RX_FIFO_RESET (1U << 6)
#define OPENLISA_UART_CMD_TX_FIFO_RESET (1U << 7)
#define OPENLISA_UART_CMD_RX_CPU_RTS (1U << 5)

#define OPENLISA_UART_CLOCK_CFG_SOURCE_SELECT (1U << 0)
#define OPENLISA_UART_CLOCK_CFG_ENABLE (1U << 1)
#define OPENLISA_UART_CLOCK_CFG_DIV_M_SHIFT 2
#define OPENLISA_UART_CLOCK_CFG_DIV_M_MASK (0x3ffU << OPENLISA_UART_CLOCK_CFG_DIV_M_SHIFT)
#define OPENLISA_UART_CLOCK_CFG_DIV_N_SHIFT 12
#define OPENLISA_UART_CLOCK_CFG_DIV_N_MASK (0x1ffU << OPENLISA_UART_CLOCK_CFG_DIV_N_SHIFT)
#define OPENLISA_UART_CLOCK_CFG_DIV_LOAD (1U << 21)

struct openlisa_uart_regs {
	volatile uint32_t ctrl;
	volatile uint32_t status;
	volatile uint32_t rxtx_buffer;
	volatile uint32_t irq_mask;
	volatile uint32_t irq_cause;
	volatile uint32_t triggers;
	volatile uint32_t cmd_set;
	volatile uint32_t cmd_clr;
	volatile uint32_t auto_baud;
};

struct openlisa_uart_clock_regs {
	volatile uint32_t cfg;
};

enum openlisa_uart_data_bits {
	OPENLISA_UART_DATA_BITS_7 = 7,
	OPENLISA_UART_DATA_BITS_8 = 8,
};

enum openlisa_uart_parity {
	OPENLISA_UART_PARITY_NONE,
	OPENLISA_UART_PARITY_ODD,
	OPENLISA_UART_PARITY_EVEN,
};

enum openlisa_uart_stop_bits {
	OPENLISA_UART_STOP_BITS_1 = 1,
	OPENLISA_UART_STOP_BITS_2 = 2,
};

enum openlisa_uart_flow_control {
	OPENLISA_UART_FLOW_CONTROL_NONE,
	OPENLISA_UART_FLOW_CONTROL_RTS_CTS,
};

struct openlisa_uart_config {
	uint32_t baudrate;
	enum openlisa_uart_data_bits data_bits;
	enum openlisa_uart_parity parity;
	enum openlisa_uart_stop_bits stop_bits;
	enum openlisa_uart_flow_control flow_control;
	bool use_divisor_16;
};

struct openlisa_uart_divider {
	uint32_t m;
	uint32_t n;
	uint32_t divisor;
};

int32_t openlisa_uart_apply_config(volatile struct openlisa_uart_regs *regs,
				   const struct openlisa_uart_config *cfg);
int32_t openlisa_uart_compute_divider(uint32_t input_clock_hz,
				      uint32_t baudrate,
				      struct openlisa_uart_divider *divider);
int32_t openlisa_uart_apply_clock_divider(
	volatile struct openlisa_uart_clock_regs *clock,
	const struct openlisa_uart_divider *divider);
int32_t openlisa_uart_configure_baudrate(
	volatile struct openlisa_uart_regs *regs,
	volatile struct openlisa_uart_clock_regs *clock,
	uint32_t input_clock_hz,
	uint32_t baudrate);
void openlisa_uart_enable(volatile struct openlisa_uart_regs *regs, bool enable);
void openlisa_uart_reset_fifos(volatile struct openlisa_uart_regs *regs);
uint32_t openlisa_uart_tx_fifo_space(volatile const struct openlisa_uart_regs *regs);
uint32_t openlisa_uart_rx_fifo_level(volatile const struct openlisa_uart_regs *regs);
int32_t openlisa_uart_poll_out(volatile struct openlisa_uart_regs *regs,
			       uint8_t byte, uint32_t timeout_us);
int32_t openlisa_uart_poll_in(volatile struct openlisa_uart_regs *regs,
			      uint8_t *byte);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_UART_H */
