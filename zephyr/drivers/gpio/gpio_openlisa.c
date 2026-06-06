/* SPDX-License-Identifier: Apache-2.0 */

#define DT_DRV_COMPAT listenai_openlisa_gpio

#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio/gpio_utils.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <openlisa/gpio.h>

typedef void (*gpio_openlisa_irq_config_func_t)(void);

struct gpio_openlisa_config {
	struct gpio_driver_config common;
	volatile struct openlisa_gpio_regs *regs;
	gpio_openlisa_irq_config_func_t irq_config_func;
	uint32_t pin_count;
};

struct gpio_openlisa_data {
	struct gpio_driver_data common;
	sys_slist_t callbacks;
	struct k_spinlock lock;
};

static int gpio_openlisa_to_errno(int32_t ret)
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

static bool gpio_openlisa_pin_valid(const struct gpio_openlisa_config *config,
				    gpio_pin_t pin)
{
	return (pin < config->pin_count) &&
	       ((config->common.port_pin_mask & BIT(pin)) != 0U);
}

static enum openlisa_gpio_pull gpio_openlisa_pull_from_flags(gpio_flags_t flags)
{
	if ((flags & GPIO_PULL_UP) != 0U) {
		return OPENLISA_GPIO_PULL_UP;
	}

	if ((flags & GPIO_PULL_DOWN) != 0U) {
		return OPENLISA_GPIO_PULL_DOWN;
	}

	return OPENLISA_GPIO_PULL_NONE;
}

static int gpio_openlisa_configure(const struct device *dev, gpio_pin_t pin,
				   gpio_flags_t flags)
{
	const struct gpio_openlisa_config *config = dev->config;
	struct gpio_openlisa_data *data = dev->data;
	struct openlisa_gpio_config hal_cfg = { 0 };
	const gpio_flags_t supported_flags =
		GPIO_INPUT | GPIO_OUTPUT | GPIO_OUTPUT_INIT_LOW |
		GPIO_OUTPUT_INIT_HIGH | GPIO_OUTPUT_INIT_LOGICAL |
		GPIO_ACTIVE_LOW | GPIO_PULL_UP | GPIO_PULL_DOWN;
	uint32_t io_flags;
	k_spinlock_key_t key;
	int ret;

	if (!gpio_openlisa_pin_valid(config, pin)) {
		return -EINVAL;
	}

	if ((flags & ~supported_flags) != 0U) {
		return -ENOTSUP;
	}

	if ((flags & GPIO_PULL_UP) != 0U && (flags & GPIO_PULL_DOWN) != 0U) {
		return -ENOTSUP;
	}

	io_flags = flags & (GPIO_INPUT | GPIO_OUTPUT);
	if ((io_flags == GPIO_DISCONNECTED) ||
	    (io_flags == (GPIO_INPUT | GPIO_OUTPUT))) {
		return -ENOTSUP;
	}

	hal_cfg.pull = gpio_openlisa_pull_from_flags(flags);

	if ((flags & GPIO_OUTPUT) != 0U) {
		hal_cfg.direction = OPENLISA_GPIO_DIRECTION_OUTPUT;
		hal_cfg.output_init =
			(flags & (GPIO_OUTPUT_INIT_HIGH | GPIO_OUTPUT_INIT_LOW)) != 0U;
		hal_cfg.output_value = (flags & GPIO_OUTPUT_INIT_HIGH) != 0U;
		if (((flags & GPIO_OUTPUT_INIT_LOGICAL) != 0U) &&
		    ((flags & GPIO_ACTIVE_LOW) != 0U)) {
			hal_cfg.output_value = !hal_cfg.output_value;
		}
	} else {
		hal_cfg.direction = OPENLISA_GPIO_DIRECTION_INPUT;
	}

	key = k_spin_lock(&data->lock);
	ret = gpio_openlisa_to_errno(openlisa_gpio_configure_pin(
		config->regs, pin, config->pin_count, &hal_cfg));
	k_spin_unlock(&data->lock, key);

	return ret;
}

static int gpio_openlisa_port_get_raw(const struct device *dev,
				      gpio_port_value_t *value)
{
	const struct gpio_openlisa_config *config = dev->config;

	*value = openlisa_gpio_port_get_raw(config->regs) &
		 config->common.port_pin_mask;

	return 0;
}

static int gpio_openlisa_port_set_masked_raw(const struct device *dev,
					     gpio_port_pins_t mask,
					     gpio_port_value_t value)
{
	const struct gpio_openlisa_config *config = dev->config;
	struct gpio_openlisa_data *data = dev->data;
	k_spinlock_key_t key;
	int ret;

	mask &= config->common.port_pin_mask;
	value &= mask;

	key = k_spin_lock(&data->lock);
	ret = gpio_openlisa_to_errno(openlisa_gpio_port_set_masked_raw(
		config->regs, mask, value));
	k_spin_unlock(&data->lock, key);

	return ret;
}

static int gpio_openlisa_port_set_bits_raw(const struct device *dev,
					   gpio_port_pins_t pins)
{
	const struct gpio_openlisa_config *config = dev->config;

	pins &= config->common.port_pin_mask;

	return gpio_openlisa_to_errno(
		openlisa_gpio_port_set_bits_raw(config->regs, pins));
}

static int gpio_openlisa_port_clear_bits_raw(const struct device *dev,
					     gpio_port_pins_t pins)
{
	const struct gpio_openlisa_config *config = dev->config;

	pins &= config->common.port_pin_mask;

	return gpio_openlisa_to_errno(
		openlisa_gpio_port_clear_bits_raw(config->regs, pins));
}

static int gpio_openlisa_port_toggle_bits(const struct device *dev,
					  gpio_port_pins_t pins)
{
	const struct gpio_openlisa_config *config = dev->config;
	struct gpio_openlisa_data *data = dev->data;
	k_spinlock_key_t key;
	int ret;

	pins &= config->common.port_pin_mask;

	key = k_spin_lock(&data->lock);
	ret = gpio_openlisa_to_errno(
		openlisa_gpio_port_toggle_bits(config->regs, pins));
	k_spin_unlock(&data->lock, key);

	return ret;
}

static enum openlisa_gpio_interrupt_mode gpio_openlisa_interrupt_mode(
	enum gpio_int_mode mode,
	enum gpio_int_trig trig)
{
	switch (mode | trig) {
	case GPIO_INT_DISABLE:
		return OPENLISA_GPIO_INTERRUPT_NONE;
	case GPIO_INT_EDGE_BOTH:
		return OPENLISA_GPIO_INTERRUPT_BOTH_EDGES;
	case GPIO_INT_EDGE_RISING:
		return OPENLISA_GPIO_INTERRUPT_RISING_EDGE;
	case GPIO_INT_EDGE_FALLING:
		return OPENLISA_GPIO_INTERRUPT_FALLING_EDGE;
	case GPIO_INT_LEVEL_HIGH:
		return OPENLISA_GPIO_INTERRUPT_HIGH_LEVEL;
	case GPIO_INT_LEVEL_LOW:
		return OPENLISA_GPIO_INTERRUPT_LOW_LEVEL;
	default:
		return (enum openlisa_gpio_interrupt_mode)UINT32_MAX;
	}
}

static int gpio_openlisa_pin_interrupt_configure(const struct device *dev,
						 gpio_pin_t pin,
						 enum gpio_int_mode mode,
						 enum gpio_int_trig trig)
{
	const struct gpio_openlisa_config *config = dev->config;
	struct gpio_openlisa_data *data = dev->data;
	enum openlisa_gpio_interrupt_mode hal_mode;
	k_spinlock_key_t key;
	int ret;

	if (!gpio_openlisa_pin_valid(config, pin)) {
		return -EINVAL;
	}

	hal_mode = gpio_openlisa_interrupt_mode(mode, trig);
	if (hal_mode == (enum openlisa_gpio_interrupt_mode)UINT32_MAX) {
		return -ENOTSUP;
	}

	key = k_spin_lock(&data->lock);
	ret = gpio_openlisa_to_errno(openlisa_gpio_configure_interrupt(
		config->regs, pin, config->pin_count, hal_mode));
	k_spin_unlock(&data->lock, key);

	return ret;
}

static int gpio_openlisa_manage_callback(const struct device *dev,
					 struct gpio_callback *callback,
					 bool set)
{
	struct gpio_openlisa_data *data = dev->data;

	return gpio_manage_callback(&data->callbacks, callback, set);
}

#ifdef CONFIG_GPIO_GET_DIRECTION
static int gpio_openlisa_port_get_direction(const struct device *dev,
					    gpio_port_pins_t map,
					    gpio_port_pins_t *inputs,
					    gpio_port_pins_t *outputs)
{
	const struct gpio_openlisa_config *config = dev->config;
	uint32_t direction = config->regs->channel_dir;

	map &= config->common.port_pin_mask;

	if (inputs != NULL) {
		*inputs = map & ~direction;
	}

	if (outputs != NULL) {
		*outputs = map & direction;
	}

	return 0;
}
#endif /* CONFIG_GPIO_GET_DIRECTION */

static void gpio_openlisa_irq_handler(const struct device *dev)
{
	const struct gpio_openlisa_config *config = dev->config;
	struct gpio_openlisa_data *data = dev->data;
	uint32_t status;

	status = openlisa_gpio_interrupt_status(config->regs) &
		 config->common.port_pin_mask;
	openlisa_gpio_clear_interrupts(config->regs, status);

	gpio_fire_callbacks(&data->callbacks, dev, status);
}

static DEVICE_API(gpio, gpio_openlisa_api) = {
	.pin_configure = gpio_openlisa_configure,
	.port_get_raw = gpio_openlisa_port_get_raw,
	.port_set_masked_raw = gpio_openlisa_port_set_masked_raw,
	.port_set_bits_raw = gpio_openlisa_port_set_bits_raw,
	.port_clear_bits_raw = gpio_openlisa_port_clear_bits_raw,
	.port_toggle_bits = gpio_openlisa_port_toggle_bits,
	.pin_interrupt_configure = gpio_openlisa_pin_interrupt_configure,
	.manage_callback = gpio_openlisa_manage_callback,
#ifdef CONFIG_GPIO_GET_DIRECTION
	.port_get_direction = gpio_openlisa_port_get_direction,
#endif /* CONFIG_GPIO_GET_DIRECTION */
};

static int gpio_openlisa_init(const struct device *dev)
{
	const struct gpio_openlisa_config *config = dev->config;

	openlisa_gpio_disable_interrupts(config->regs, UINT32_MAX);
	openlisa_gpio_clear_interrupts(config->regs, UINT32_MAX);

	config->irq_config_func();

	return 0;
}

#define GPIO_OPENLISA_INIT(inst)						\
	BUILD_ASSERT(DT_INST_REG_SIZE(inst) >= sizeof(struct openlisa_gpio_regs), \
		     "OpenLISA GPIO reg size is smaller than the HAL register map"); \
	BUILD_ASSERT(DT_INST_PROP(inst, ngpios) > 0,			\
		     "OpenLISA GPIO ngpios must be greater than zero");	\
	BUILD_ASSERT(DT_INST_PROP(inst, ngpios) <= 32,			\
		     "OpenLISA GPIO supports at most 32 pins per port");	\
	static void gpio_openlisa_irq_config_func_##inst(void);		\
	static struct gpio_openlisa_data gpio_openlisa_data_##inst;	\
	static const struct gpio_openlisa_config gpio_openlisa_config_##inst = { \
		.common = GPIO_COMMON_CONFIG_FROM_DT_INST(inst),	\
		.regs = (volatile struct openlisa_gpio_regs *)DT_INST_REG_ADDR(inst), \
		.irq_config_func = gpio_openlisa_irq_config_func_##inst,	\
		.pin_count = DT_INST_PROP(inst, ngpios),		\
	};								\
	DEVICE_DT_INST_DEFINE(inst, gpio_openlisa_init, NULL,		\
			      &gpio_openlisa_data_##inst,		\
			      &gpio_openlisa_config_##inst, PRE_KERNEL_1, \
			      CONFIG_GPIO_INIT_PRIORITY, &gpio_openlisa_api); \
	static void gpio_openlisa_irq_config_func_##inst(void)		\
	{								\
		IRQ_CONNECT(DT_INST_IRQN(inst), DT_INST_IRQ(inst, priority), \
			    gpio_openlisa_irq_handler,			\
			    DEVICE_DT_INST_GET(inst), 0);		\
		irq_enable(DT_INST_IRQN(inst));				\
	}

DT_INST_FOREACH_STATUS_OKAY(GPIO_OPENLISA_INIT)
