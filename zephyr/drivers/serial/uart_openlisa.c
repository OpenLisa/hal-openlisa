/* SPDX-License-Identifier: Apache-2.0 */

#define DT_DRV_COMPAT listenai_openlisa_uart

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/util.h>

#include <openlisa/iomux.h>
#include <openlisa/uart.h>

struct uart_openlisa_config {
	volatile struct openlisa_uart_regs *regs;
	volatile struct openlisa_uart_clock_regs *clock;
	volatile uint32_t *pinmux;
	volatile uint32_t *aon_pinmux;
	uint32_t input_clock_hz;
	uint8_t rx_pin;
	uint8_t tx_pin;
	uint8_t pinmux_function;
	uint8_t aon_pinmux_function;
	bool pinmux_enabled;
};

struct uart_openlisa_data {
	struct uart_config uart_cfg;
};

static int uart_openlisa_to_errno(int32_t ret)
{
	switch (ret) {
	case OPENLISA_OK:
		return 0;
	case OPENLISA_ERROR_BUSY:
		return -EBUSY;
	case OPENLISA_ERROR_TIMEOUT:
		return -ETIMEDOUT;
	case OPENLISA_ERROR_UNSUPPORTED:
		return -ENOTSUP;
	case OPENLISA_ERROR_PARAMETER:
		return -EINVAL;
	default:
		return -EIO;
	}
}

static int uart_openlisa_convert_data_bits(uint8_t data_bits,
					   enum openlisa_uart_data_bits *hal_data_bits)
{
	switch (data_bits) {
	case UART_CFG_DATA_BITS_7:
		*hal_data_bits = OPENLISA_UART_DATA_BITS_7;
		return 0;
	case UART_CFG_DATA_BITS_8:
		*hal_data_bits = OPENLISA_UART_DATA_BITS_8;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static int uart_openlisa_convert_parity(uint8_t parity,
					enum openlisa_uart_parity *hal_parity)
{
	switch (parity) {
	case UART_CFG_PARITY_NONE:
		*hal_parity = OPENLISA_UART_PARITY_NONE;
		return 0;
	case UART_CFG_PARITY_ODD:
		*hal_parity = OPENLISA_UART_PARITY_ODD;
		return 0;
	case UART_CFG_PARITY_EVEN:
		*hal_parity = OPENLISA_UART_PARITY_EVEN;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static int uart_openlisa_convert_stop_bits(uint8_t stop_bits,
					   enum openlisa_uart_stop_bits *hal_stop_bits)
{
	switch (stop_bits) {
	case UART_CFG_STOP_BITS_1:
		*hal_stop_bits = OPENLISA_UART_STOP_BITS_1;
		return 0;
	case UART_CFG_STOP_BITS_2:
		*hal_stop_bits = OPENLISA_UART_STOP_BITS_2;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static int uart_openlisa_convert_flow_ctrl(uint8_t flow_ctrl,
					   enum openlisa_uart_flow_control *hal_flow_ctrl)
{
	switch (flow_ctrl) {
	case UART_CFG_FLOW_CTRL_NONE:
		*hal_flow_ctrl = OPENLISA_UART_FLOW_CONTROL_NONE;
		return 0;
	case UART_CFG_FLOW_CTRL_RTS_CTS:
		*hal_flow_ctrl = OPENLISA_UART_FLOW_CONTROL_RTS_CTS;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static int uart_openlisa_to_hal_config(const struct uart_config *uart_cfg,
				       struct openlisa_uart_config *hal_cfg)
{
	int ret;

	if ((uart_cfg == NULL) || (hal_cfg == NULL) || (uart_cfg->baudrate == 0U)) {
		return -EINVAL;
	}

	memset(hal_cfg, 0, sizeof(*hal_cfg));
	hal_cfg->baudrate = uart_cfg->baudrate;
	hal_cfg->use_divisor_16 = true;

	ret = uart_openlisa_convert_data_bits(uart_cfg->data_bits, &hal_cfg->data_bits);
	if (ret < 0) {
		return ret;
	}

	ret = uart_openlisa_convert_parity(uart_cfg->parity, &hal_cfg->parity);
	if (ret < 0) {
		return ret;
	}

	ret = uart_openlisa_convert_stop_bits(uart_cfg->stop_bits, &hal_cfg->stop_bits);
	if (ret < 0) {
		return ret;
	}

	return uart_openlisa_convert_flow_ctrl(uart_cfg->flow_ctrl, &hal_cfg->flow_control);
}

static int uart_openlisa_set_config(const struct device *dev,
				    const struct uart_config *cfg)
{
	const struct uart_openlisa_config *config = dev->config;
	struct openlisa_uart_config hal_cfg;
	struct openlisa_uart_divider divider = { 0 };
	int ret;

	ret = uart_openlisa_to_hal_config(cfg, &hal_cfg);
	if (ret < 0) {
		return ret;
	}

	if ((config->clock != NULL) && (config->input_clock_hz != 0U)) {
		ret = openlisa_uart_compute_divider(config->input_clock_hz,
						    cfg->baudrate, &divider);
		if (ret != OPENLISA_OK) {
			return uart_openlisa_to_errno(ret);
		}

		hal_cfg.use_divisor_16 = (divider.divisor == 16U);
		ret = openlisa_uart_apply_clock_divider(config->clock, &divider);
		if (ret != OPENLISA_OK) {
			return uart_openlisa_to_errno(ret);
		}
	}

	return uart_openlisa_to_errno(openlisa_uart_apply_config(config->regs, &hal_cfg));
}

static int uart_openlisa_configure_pin(volatile uint32_t *pinmux,
				       uint8_t pin, uint8_t function)
{
	return uart_openlisa_to_errno(
		openlisa_iomux_set_function(&pinmux[pin], function));
}

static int uart_openlisa_configure_pinmux(
	const struct uart_openlisa_config *config)
{
	int ret;

	if (!config->pinmux_enabled || (config->pinmux == NULL)) {
		return 0;
	}

	if (config->aon_pinmux != NULL) {
		ret = uart_openlisa_configure_pin(config->aon_pinmux,
						  config->rx_pin,
						  config->aon_pinmux_function);
		if (ret < 0) {
			return ret;
		}

		ret = uart_openlisa_configure_pin(config->aon_pinmux,
						  config->tx_pin,
						  config->aon_pinmux_function);
		if (ret < 0) {
			return ret;
		}
	}

	ret = uart_openlisa_configure_pin(config->pinmux, config->rx_pin,
					  config->pinmux_function);
	if (ret < 0) {
		return ret;
	}

	return uart_openlisa_configure_pin(config->pinmux, config->tx_pin,
					   config->pinmux_function);
}

static int uart_openlisa_init(const struct device *dev)
{
	const struct uart_openlisa_config *config = dev->config;
	struct uart_openlisa_data *data = dev->data;
	int ret;

	ret = uart_openlisa_configure_pinmux(config);
	if (ret < 0) {
		return ret;
	}

	ret = uart_openlisa_set_config(dev, &data->uart_cfg);
	if (ret < 0) {
		return ret;
	}

	openlisa_uart_reset_fifos(config->regs);
	openlisa_uart_enable(config->regs, true);

	return 0;
}

static int uart_openlisa_poll_in(const struct device *dev, unsigned char *c)
{
	const struct uart_openlisa_config *config = dev->config;
	uint8_t byte;
	int32_t ret;

	ret = openlisa_uart_poll_in(config->regs, &byte);
	if (ret != OPENLISA_OK) {
		return -1;
	}

	*c = byte;

	return 0;
}

static void uart_openlisa_poll_out(const struct device *dev, unsigned char c)
{
	const struct uart_openlisa_config *config = dev->config;

	(void)openlisa_uart_poll_out(config->regs, (uint8_t)c, UINT32_MAX);
}

#ifdef CONFIG_UART_USE_RUNTIME_CONFIGURE
static int uart_openlisa_configure(const struct device *dev,
				   const struct uart_config *cfg)
{
	struct uart_openlisa_data *data = dev->data;
	int ret;

	ret = uart_openlisa_set_config(dev, cfg);
	if (ret < 0) {
		return ret;
	}

	data->uart_cfg = *cfg;

	return 0;
}

static int uart_openlisa_config_get(const struct device *dev,
				    struct uart_config *cfg)
{
	struct uart_openlisa_data *data = dev->data;

	if (cfg == NULL) {
		return -EINVAL;
	}

	*cfg = data->uart_cfg;

	return 0;
}
#endif /* CONFIG_UART_USE_RUNTIME_CONFIGURE */

static DEVICE_API(uart, uart_openlisa_driver_api) = {
	.poll_in = uart_openlisa_poll_in,
	.poll_out = uart_openlisa_poll_out,
#ifdef CONFIG_UART_USE_RUNTIME_CONFIGURE
	.configure = uart_openlisa_configure,
	.config_get = uart_openlisa_config_get,
#endif /* CONFIG_UART_USE_RUNTIME_CONFIGURE */
};

#define UART_OPENLISA_DATA_BITS_5 UART_CFG_DATA_BITS_5
#define UART_OPENLISA_DATA_BITS_6 UART_CFG_DATA_BITS_6
#define UART_OPENLISA_DATA_BITS_7 UART_CFG_DATA_BITS_7
#define UART_OPENLISA_DATA_BITS_8 UART_CFG_DATA_BITS_8
#define UART_OPENLISA_DATA_BITS_9 UART_CFG_DATA_BITS_9
#define UART_OPENLISA_DT_DATA_BITS(inst) \
	UTIL_CAT(UART_OPENLISA_DATA_BITS_, DT_INST_PROP_OR(inst, data_bits, 8))

#define UART_OPENLISA_DT_FLOW_CTRL(inst) \
	COND_CODE_1(DT_INST_PROP_OR(inst, hw_flow_control, 0), \
		    (UART_CFG_FLOW_CTRL_RTS_CTS), \
		    (UART_CFG_FLOW_CTRL_NONE))

#define UART_OPENLISA_DT_REGS(inst) \
	((volatile struct openlisa_uart_regs *)DT_INST_REG_ADDR_BY_NAME_OR(inst, uart, \
									   DT_INST_REG_ADDR(inst)))

#define UART_OPENLISA_DT_REG_SIZE(inst) \
	DT_INST_REG_SIZE_BY_NAME_OR(inst, uart, DT_INST_REG_SIZE(inst))

#define UART_OPENLISA_DT_CLOCK(inst) \
	COND_CODE_1(DT_INST_REG_HAS_NAME(inst, clock_cfg), \
		    ((volatile struct openlisa_uart_clock_regs *) \
		     DT_INST_REG_ADDR_BY_NAME(inst, clock_cfg)), \
		    (NULL))

#define UART_OPENLISA_DT_PINMUX(inst) \
	COND_CODE_1(DT_INST_REG_HAS_NAME(inst, pinmux), \
		    ((volatile uint32_t *)DT_INST_REG_ADDR_BY_NAME(inst, pinmux)), \
		    (NULL))

#define UART_OPENLISA_DT_AON_PINMUX(inst) \
	COND_CODE_1(DT_INST_REG_HAS_NAME(inst, aon_pinmux), \
		    ((volatile uint32_t *)DT_INST_REG_ADDR_BY_NAME(inst, aon_pinmux)), \
		    (NULL))

#define UART_OPENLISA_CLOCK_ASSERT(inst) \
	COND_CODE_1(DT_INST_REG_HAS_NAME(inst, clock_cfg), \
		    (BUILD_ASSERT(DT_INST_REG_SIZE_BY_NAME(inst, clock_cfg) >= \
				  sizeof(struct openlisa_uart_clock_regs), \
				  "OpenLISA UART clock-cfg reg size is too small");), \
		    ())

#define UART_OPENLISA_INIT(inst)						\
	BUILD_ASSERT(UART_OPENLISA_DT_REG_SIZE(inst) >=			\
		     sizeof(struct openlisa_uart_regs),			\
		     "OpenLISA UART reg size is smaller than the HAL register map");	\
	UART_OPENLISA_CLOCK_ASSERT(inst)					\
	static struct uart_openlisa_data uart_openlisa_data_##inst = {		\
		.uart_cfg = {							\
			.baudrate = DT_INST_PROP(inst, current_speed),		\
			.parity = DT_INST_ENUM_IDX_OR(inst, parity,		\
						      UART_CFG_PARITY_NONE),	\
			.stop_bits = DT_INST_ENUM_IDX_OR(inst, stop_bits,	\
							 UART_CFG_STOP_BITS_1),	\
			.data_bits = UART_OPENLISA_DT_DATA_BITS(inst),		\
			.flow_ctrl = UART_OPENLISA_DT_FLOW_CTRL(inst),		\
		},								\
	};									\
	static const struct uart_openlisa_config uart_openlisa_config_##inst = {	\
		.regs = UART_OPENLISA_DT_REGS(inst),				\
		.clock = UART_OPENLISA_DT_CLOCK(inst),				\
		.pinmux = UART_OPENLISA_DT_PINMUX(inst),			\
		.aon_pinmux = UART_OPENLISA_DT_AON_PINMUX(inst),		\
		.input_clock_hz = DT_INST_PROP_OR(inst, clock_frequency, 0),	\
		.rx_pin = DT_INST_PROP_OR(inst, rx_pin, 0),			\
		.tx_pin = DT_INST_PROP_OR(inst, tx_pin, 0),			\
		.pinmux_function = DT_INST_PROP_OR(inst, pinmux_function, 0),	\
		.aon_pinmux_function = DT_INST_PROP_OR(inst, aon_pinmux_function, 0), \
		.pinmux_enabled = DT_INST_REG_HAS_NAME(inst, pinmux),		\
	};									\
	DEVICE_DT_INST_DEFINE(inst, uart_openlisa_init, NULL,			\
			      &uart_openlisa_data_##inst,			\
			      &uart_openlisa_config_##inst, PRE_KERNEL_1,	\
			      CONFIG_SERIAL_INIT_PRIORITY,			\
			      &uart_openlisa_driver_api);

DT_INST_FOREACH_STATUS_OKAY(UART_OPENLISA_INIT)
