/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/platform.h>
#include <openlisa/uart.h>

#define OPENLISA_UART_CLOCK_DIV_M_MAX 1023U
#define OPENLISA_UART_CLOCK_DIV_N_MAX 511U

static uint32_t gcd_u32(uint32_t a, uint32_t b)
{
	while (b != 0U) {
		uint32_t t = a % b;

		a = b;
		b = t;
	}

	return a;
}

static uint32_t nearest_n(uint32_t n1, uint32_t m1, uint32_t m)
{
	uint32_t n = (uint64_t)m * n1 / m1;
	int32_t err0 = 0;
	int32_t err1 = 1 << 30;

	if (n == 0U) {
		return 0;
	}

	for (; n < m; n++) {
		err0 = (int32_t)((uint64_t)m * n1 - (uint64_t)m1 * n);
		if (err0 <= 0) {
			break;
		}
		err1 = err0;
	}

	if (err0 != 0) {
		err0 = -err0;
		n = (err0 <= err1) ? n : (n - 1U);
	}

	return n;
}

static int32_t compute_divider_for_mode(uint32_t input_clock_hz,
					uint32_t baudrate,
					uint32_t divisor,
					struct openlisa_uart_divider *divider,
					uint32_t *error)
{
	uint32_t gcd;
	uint32_t m;
	uint32_t n;
	uint64_t target;
	uint64_t actual;

	target = (uint64_t)divisor * baudrate;
	if (target == 0U || target > UINT32_MAX) {
		return OPENLISA_ERROR_PARAMETER;
	}

	gcd = gcd_u32(input_clock_hz, (uint32_t)target);
	m = input_clock_hz / gcd;
	n = (uint32_t)target / gcd;

	if ((n == 0U) || ((uint64_t)n * 2U > m)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	if (m > OPENLISA_UART_CLOCK_DIV_M_MAX) {
		n = nearest_n(n, m, OPENLISA_UART_CLOCK_DIV_M_MAX);
		if (n == 0U) {
			return OPENLISA_ERROR_UNSUPPORTED;
		}
		if (n > OPENLISA_UART_CLOCK_DIV_N_MAX) {
			n = OPENLISA_UART_CLOCK_DIV_N_MAX;
		}
		m = OPENLISA_UART_CLOCK_DIV_M_MAX;
	}

	actual = (uint64_t)n * input_clock_hz / m;
	*error = (target > actual) ? (uint32_t)(target - actual) :
				     (uint32_t)(actual - target);
	divider->m = m;
	divider->n = n;
	divider->divisor = divisor;

	return OPENLISA_OK;
}

int32_t openlisa_uart_compute_divider(uint32_t input_clock_hz,
				      uint32_t baudrate,
				      struct openlisa_uart_divider *divider)
{
	struct openlisa_uart_divider div4 = { 0 };
	struct openlisa_uart_divider div16 = { 0 };
	uint32_t error4 = UINT32_MAX;
	uint32_t error16 = UINT32_MAX;
	int32_t ret4;
	int32_t ret16;

	if ((input_clock_hz == 0U) || (baudrate == 0U) || (divider == NULL)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	ret4 = compute_divider_for_mode(input_clock_hz, baudrate, 4U,
					&div4, &error4);
	ret16 = compute_divider_for_mode(input_clock_hz, baudrate, 16U,
					 &div16, &error16);

	if ((ret4 != OPENLISA_OK) && (ret16 != OPENLISA_OK)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	*divider = (error16 < error4) ? div16 : div4;

	return OPENLISA_OK;
}

int32_t openlisa_uart_apply_clock_divider(
	volatile struct openlisa_uart_clock_regs *clock,
	const struct openlisa_uart_divider *divider)
{
	uint32_t cfg;

	if ((clock == NULL) || (divider == NULL) ||
	    (divider->m == 0U) || (divider->m > OPENLISA_UART_CLOCK_DIV_M_MAX) ||
	    (divider->n == 0U) || (divider->n > OPENLISA_UART_CLOCK_DIV_N_MAX)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if ((divider->divisor != 4U) && (divider->divisor != 16U)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	cfg = clock->cfg;
	cfg &= ~(OPENLISA_UART_CLOCK_CFG_DIV_M_MASK |
		 OPENLISA_UART_CLOCK_CFG_DIV_N_MASK |
		 OPENLISA_UART_CLOCK_CFG_DIV_LOAD);
	clock->cfg = cfg;

	cfg |= (divider->m << OPENLISA_UART_CLOCK_CFG_DIV_M_SHIFT) |
	       (divider->n << OPENLISA_UART_CLOCK_CFG_DIV_N_SHIFT) |
	       OPENLISA_UART_CLOCK_CFG_ENABLE |
	       OPENLISA_UART_CLOCK_CFG_DIV_LOAD;
	clock->cfg = cfg;

	return OPENLISA_OK;
}

int32_t openlisa_uart_configure_baudrate(
	volatile struct openlisa_uart_regs *regs,
	volatile struct openlisa_uart_clock_regs *clock,
	uint32_t input_clock_hz,
	uint32_t baudrate)
{
	struct openlisa_uart_divider divider = { 0 };
	uint32_t ctrl;
	int32_t ret;

	if ((regs == NULL) || (clock == NULL)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	ret = openlisa_uart_compute_divider(input_clock_hz, baudrate, &divider);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	ret = openlisa_uart_apply_clock_divider(clock, &divider);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	ctrl = regs->ctrl & ~OPENLISA_UART_CTRL_DIVISOR_MODE;
	if (divider.divisor == 16U) {
		ctrl |= OPENLISA_UART_CTRL_DIVISOR_MODE;
	}
	regs->ctrl = ctrl;

	return OPENLISA_OK;
}

static int32_t validate_config(const struct openlisa_uart_config *cfg)
{
	if ((cfg == NULL) || (cfg->baudrate == 0U)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if ((cfg->data_bits != OPENLISA_UART_DATA_BITS_7) &&
	    (cfg->data_bits != OPENLISA_UART_DATA_BITS_8)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	if ((cfg->parity != OPENLISA_UART_PARITY_NONE) &&
	    (cfg->parity != OPENLISA_UART_PARITY_ODD) &&
	    (cfg->parity != OPENLISA_UART_PARITY_EVEN)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	if ((cfg->stop_bits != OPENLISA_UART_STOP_BITS_1) &&
	    (cfg->stop_bits != OPENLISA_UART_STOP_BITS_2)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	if ((cfg->flow_control != OPENLISA_UART_FLOW_CONTROL_NONE) &&
	    (cfg->flow_control != OPENLISA_UART_FLOW_CONTROL_RTS_CTS)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	return OPENLISA_OK;
}

int32_t openlisa_uart_apply_config(volatile struct openlisa_uart_regs *regs,
				   const struct openlisa_uart_config *cfg)
{
	uint32_t ctrl;
	int32_t ret;

	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	ret = validate_config(cfg);
	if (ret != OPENLISA_OK) {
		return ret;
	}

	ctrl = regs->ctrl;
	ctrl &= ~(OPENLISA_UART_CTRL_DATA_BITS |
		  OPENLISA_UART_CTRL_STOP_BITS |
		  OPENLISA_UART_CTRL_PARITY_ENABLE |
		  OPENLISA_UART_CTRL_PARITY_SELECT_MASK |
		  OPENLISA_UART_CTRL_DIVISOR_MODE |
		  OPENLISA_UART_CTRL_AUTO_FLOW_CONTROL);

	if (cfg->data_bits == OPENLISA_UART_DATA_BITS_8) {
		ctrl |= OPENLISA_UART_CTRL_DATA_BITS;
	}

	if (cfg->stop_bits == OPENLISA_UART_STOP_BITS_2) {
		ctrl |= OPENLISA_UART_CTRL_STOP_BITS;
	}

	if (cfg->parity == OPENLISA_UART_PARITY_EVEN) {
		ctrl |= OPENLISA_UART_CTRL_PARITY_ENABLE |
			OPENLISA_UART_CTRL_PARITY_SELECT_EVEN;
	} else if (cfg->parity == OPENLISA_UART_PARITY_ODD) {
		ctrl |= OPENLISA_UART_CTRL_PARITY_ENABLE |
			OPENLISA_UART_CTRL_PARITY_SELECT_ODD;
	}

	if (cfg->use_divisor_16) {
		ctrl |= OPENLISA_UART_CTRL_DIVISOR_MODE;
	}

	if (cfg->flow_control == OPENLISA_UART_FLOW_CONTROL_RTS_CTS) {
		ctrl |= OPENLISA_UART_CTRL_AUTO_FLOW_CONTROL;
		regs->cmd_set = OPENLISA_UART_CMD_RX_RTS;
		regs->triggers = (regs->triggers &
				  ~OPENLISA_UART_TRIGGERS_AFC_LEVEL_MASK) |
				 (63U << OPENLISA_UART_TRIGGERS_AFC_LEVEL_SHIFT);
	} else {
		regs->cmd_clr = OPENLISA_UART_CMD_RX_CPU_RTS;
	}

	regs->ctrl = ctrl;

	return OPENLISA_OK;
}

void openlisa_uart_enable(volatile struct openlisa_uart_regs *regs, bool enable)
{
	if (regs == NULL) {
		return;
	}

	if (enable) {
		regs->ctrl |= OPENLISA_UART_CTRL_ENABLE;
	} else {
		regs->ctrl &= ~OPENLISA_UART_CTRL_ENABLE;
	}
}

void openlisa_uart_reset_fifos(volatile struct openlisa_uart_regs *regs)
{
	if (regs == NULL) {
		return;
	}

	regs->cmd_set = OPENLISA_UART_CMD_TX_FIFO_RESET |
			OPENLISA_UART_CMD_RX_FIFO_RESET;
}

uint32_t openlisa_uart_tx_fifo_space(volatile const struct openlisa_uart_regs *regs)
{
	if (regs == NULL) {
		return 0;
	}

	return (regs->status & OPENLISA_UART_STATUS_TX_FIFO_SPACE_MASK) >>
	       OPENLISA_UART_STATUS_TX_FIFO_SPACE_SHIFT;
}

uint32_t openlisa_uart_rx_fifo_level(volatile const struct openlisa_uart_regs *regs)
{
	if (regs == NULL) {
		return 0;
	}

	return (regs->status & OPENLISA_UART_STATUS_RX_FIFO_LEVEL_MASK) >>
	       OPENLISA_UART_STATUS_RX_FIFO_LEVEL_SHIFT;
}

int32_t openlisa_uart_poll_out(volatile struct openlisa_uart_regs *regs,
			       uint8_t byte, uint32_t timeout_us)
{
	uint32_t waited = 0;

	if (regs == NULL) {
		return OPENLISA_ERROR_PARAMETER;
	}

	while (openlisa_uart_tx_fifo_space(regs) == 0U) {
		if (waited >= timeout_us) {
			return OPENLISA_ERROR_TIMEOUT;
		}
		openlisa_platform_udelay(1);
		waited++;
	}

	regs->rxtx_buffer = byte;

	return OPENLISA_OK;
}

int32_t openlisa_uart_poll_in(volatile struct openlisa_uart_regs *regs,
			      uint8_t *byte)
{
	if ((regs == NULL) || (byte == NULL)) {
		return OPENLISA_ERROR_PARAMETER;
	}

	if (openlisa_uart_rx_fifo_level(regs) == 0U) {
		return OPENLISA_ERROR_BUSY;
	}

	*byte = (uint8_t)(regs->rxtx_buffer & 0xffU);

	return OPENLISA_OK;
}
