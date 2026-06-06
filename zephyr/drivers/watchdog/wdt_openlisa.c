/* SPDX-License-Identifier: Apache-2.0 */

#define DT_DRV_COMPAT listenai_openlisa_watchdog

#include <openlisa/watchdog.h>

#include <zephyr/device.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/kernel.h>
#include <zephyr/spinlock.h>

struct wdt_openlisa_config {
	volatile struct openlisa_wdt_regs *regs;
	uint32_t clock_hz;
	enum openlisa_wdt_clock_source clock_source;
};

struct wdt_openlisa_data {
	struct k_spinlock lock;
	bool timeout_valid;
	bool started;
	enum openlisa_wdt_interrupt_time interrupt_time;
	enum openlisa_wdt_reset_time reset_time;
};

static int wdt_openlisa_disable(const struct device *dev)
{
	const struct wdt_openlisa_config *cfg = dev->config;
	struct wdt_openlisa_data *data = dev->data;
	k_spinlock_key_t key = k_spin_lock(&data->lock);
	int32_t ret;

	ret = openlisa_wdt_disable(cfg->regs);
	data->started = false;

	k_spin_unlock(&data->lock, key);

	return (ret == OPENLISA_OK) ? 0 : -EIO;
}

static int wdt_openlisa_setup(const struct device *dev, uint8_t options)
{
	const struct wdt_openlisa_config *cfg = dev->config;
	struct wdt_openlisa_data *data = dev->data;
	struct openlisa_wdt_config hal_cfg;
	k_spinlock_key_t key;
	int32_t ret;

	if ((options & (WDT_OPT_PAUSE_IN_SLEEP |
			WDT_OPT_PAUSE_HALTED_BY_DBG)) != 0U) {
		return -ENOTSUP;
	}

	key = k_spin_lock(&data->lock);

	if (!data->timeout_valid) {
		k_spin_unlock(&data->lock, key);
		return -EINVAL;
	}

	hal_cfg.clock_source = cfg->clock_source;
	hal_cfg.interrupt_time = data->interrupt_time;
	hal_cfg.reset_time = data->reset_time;
	hal_cfg.interrupt_enable = false;
	hal_cfg.reset_enable = true;

	ret = openlisa_wdt_configure(cfg->regs, &hal_cfg);
	if (ret == OPENLISA_OK) {
		ret = openlisa_wdt_enable(cfg->regs);
	}
	if (ret == OPENLISA_OK) {
		data->started = true;
	}

	k_spin_unlock(&data->lock, key);

	return (ret == OPENLISA_OK) ? 0 : -EIO;
}

static int wdt_openlisa_install_timeout(const struct device *dev,
					const struct wdt_timeout_cfg *timeout)
{
	const struct wdt_openlisa_config *cfg = dev->config;
	struct wdt_openlisa_data *data = dev->data;
	enum openlisa_wdt_interrupt_time interrupt_time;
	k_spinlock_key_t key;
	int32_t ret;

	if (timeout == NULL) {
		return -EINVAL;
	}

	if ((timeout->window.min != 0U) || (timeout->window.max == 0U)) {
		return -EINVAL;
	}

	if (timeout->callback != NULL) {
		return -ENOTSUP;
	}

	if ((timeout->flags != WDT_FLAG_RESET_SOC) &&
	    (timeout->flags != WDT_FLAG_RESET_CPU_CORE)) {
		return -ENOTSUP;
	}

	ret = openlisa_wdt_select_interrupt_time(cfg->clock_hz,
						 timeout->window.max,
						 &interrupt_time);
	if (ret != OPENLISA_OK) {
		return -EINVAL;
	}

	key = k_spin_lock(&data->lock);

	if (data->timeout_valid) {
		k_spin_unlock(&data->lock, key);
		return -ENOMEM;
	}

	data->interrupt_time = interrupt_time;
	data->reset_time = OPENLISA_WDT_RESET_TIME_2_14;
	data->timeout_valid = true;

	k_spin_unlock(&data->lock, key);

	return 0;
}

static int wdt_openlisa_feed(const struct device *dev, int channel_id)
{
	const struct wdt_openlisa_config *cfg = dev->config;
	struct wdt_openlisa_data *data = dev->data;
	k_spinlock_key_t key;
	int32_t ret;

	if (channel_id != 0) {
		return -EINVAL;
	}

	key = k_spin_lock(&data->lock);
	ret = openlisa_wdt_refresh(cfg->regs);
	k_spin_unlock(&data->lock, key);

	return (ret == OPENLISA_OK) ? 0 : -EIO;
}

static int wdt_openlisa_init(const struct device *dev)
{
	const struct wdt_openlisa_config *cfg = dev->config;

	(void)openlisa_wdt_disable(cfg->regs);

	return 0;
}

static DEVICE_API(wdt, wdt_openlisa_api) = {
	.setup = wdt_openlisa_setup,
	.disable = wdt_openlisa_disable,
	.install_timeout = wdt_openlisa_install_timeout,
	.feed = wdt_openlisa_feed,
};

#define OPENLISA_WDT_CLOCK_SOURCE(inst) \
	COND_CODE_1(DT_ENUM_IDX_OR(DT_DRV_INST(inst), clock_source, 0), \
		    (OPENLISA_WDT_CLOCK_APB), (OPENLISA_WDT_CLOCK_32K))

#define OPENLISA_WDT_INIT(inst) \
	static const struct wdt_openlisa_config wdt_openlisa_##inst##_cfg = { \
		.regs = (volatile struct openlisa_wdt_regs *)DT_INST_REG_ADDR(inst), \
		.clock_hz = DT_INST_PROP(inst, clock_frequency), \
		.clock_source = OPENLISA_WDT_CLOCK_SOURCE(inst), \
	}; \
	static struct wdt_openlisa_data wdt_openlisa_##inst##_data; \
	DEVICE_DT_INST_DEFINE(inst, wdt_openlisa_init, NULL, \
			      &wdt_openlisa_##inst##_data, \
			      &wdt_openlisa_##inst##_cfg, POST_KERNEL, \
			      CONFIG_KERNEL_INIT_PRIORITY_DEVICE, \
			      &wdt_openlisa_api);

DT_INST_FOREACH_STATUS_OKAY(OPENLISA_WDT_INIT)
