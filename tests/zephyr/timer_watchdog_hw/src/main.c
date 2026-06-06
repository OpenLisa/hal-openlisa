/* SPDX-License-Identifier: Apache-2.0 */

#include <zephyr/device.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/kernel.h>
#include <zephyr/sys_clock.h>
#include <zephyr/sys/printk.h>

#define WDT_NODE DT_ALIAS(watchdog0)

#define TIMER_SLEEP_MS 200U
#define TIMER_STEPS 3U
#define WDT_WINDOW_MS 500U
#define WDT_FEED_DELAY_MS 100U
#define WDT_FEED_COUNT 5U

static int validate_timer(void)
{
	uint32_t last_ms = k_uptime_get_32();
	uint32_t last_cycles = sys_clock_cycle_get_32();
	uint32_t cycles_per_ms = sys_clock_hw_cycles_per_sec() / 1000U;
	uint32_t expected_cycles = cycles_per_ms * TIMER_SLEEP_MS;

	printk("TIMER HW START: hz=%u\n", sys_clock_hw_cycles_per_sec());

	for (uint32_t i = 0U; i < TIMER_STEPS; i++) {
		uint32_t now_ms;
		uint32_t now_cycles;
		uint32_t delta_ms;
		uint32_t delta_cycles;

		k_msleep(TIMER_SLEEP_MS);

		now_ms = k_uptime_get_32();
		now_cycles = sys_clock_cycle_get_32();
		delta_ms = now_ms - last_ms;
		delta_cycles = now_cycles - last_cycles;

		if ((delta_ms < 150U) || (delta_ms > 350U)) {
			printk("TIMER HW FAIL: step=%u delta_ms=%u cycles=%u\n",
			       i, delta_ms, delta_cycles);
			return -EINVAL;
		}

		if ((expected_cycles != 0U) &&
		    ((delta_cycles < (expected_cycles / 2U)) ||
		     (delta_cycles > (expected_cycles * 2U)))) {
			printk("TIMER HW FAIL: step=%u delta_ms=%u cycles=%u expected=%u\n",
			       i, delta_ms, delta_cycles, expected_cycles);
			return -EINVAL;
		}

		printk("TIMER HW PASS: step=%u delta_ms=%u cycles=%u\n",
		       i, delta_ms, delta_cycles);

		last_ms = now_ms;
		last_cycles = now_cycles;
	}

	return 0;
}

static int validate_watchdog(void)
{
	const struct device *const wdt = DEVICE_DT_GET(WDT_NODE);
	struct wdt_timeout_cfg cfg = {
		.flags = WDT_FLAG_RESET_SOC,
		.window.min = 0U,
		.window.max = WDT_WINDOW_MS,
	};
	int channel;
	int ret;

	printk("WATCHDOG HW START\n");

	if (!device_is_ready(wdt)) {
		printk("WATCHDOG HW FAIL: device not ready\n");
		return -ENODEV;
	}

	channel = wdt_install_timeout(wdt, &cfg);
	if (channel < 0) {
		printk("WATCHDOG HW FAIL: install=%d\n", channel);
		return channel;
	}

	ret = wdt_setup(wdt, 0U);
	if (ret < 0) {
		printk("WATCHDOG HW FAIL: setup=%d\n", ret);
		return ret;
	}

	for (uint32_t i = 0U; i < WDT_FEED_COUNT; i++) {
		k_msleep(WDT_FEED_DELAY_MS);
		ret = wdt_feed(wdt, channel);
		if (ret < 0) {
			printk("WATCHDOG HW FAIL: feed step=%u ret=%d\n", i, ret);
			return ret;
		}
		printk("WATCHDOG HW FEED PASS: step=%u uptime=%u\n",
		       i, k_uptime_get_32());
	}

	printk("WATCHDOG HW RESET ARMED: stop feeding now\n");

	for (;;) {
		k_msleep(1000U);
		printk("WATCHDOG HW WAIT: uptime=%u\n", k_uptime_get_32());
	}

	return 0;
}

int main(void)
{
	int ret;

	printk("OpenLISA ARCS timer/watchdog hardware validation\n");

	ret = validate_timer();
	if (ret != 0) {
		printk("OpenLISA TIMER/WATCHDOG HW RESULT: FAIL\n");
		return ret;
	}

	ret = validate_watchdog();
	if (ret != 0) {
		printk("OpenLISA TIMER/WATCHDOG HW RESULT: FAIL\n");
		return ret;
	}

	return 0;
}
