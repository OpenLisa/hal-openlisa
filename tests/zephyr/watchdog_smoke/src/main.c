/* SPDX-License-Identifier: Apache-2.0 */

#include <zephyr/device.h>
#include <zephyr/kernel.h>

#define WDT_NODE DT_ALIAS(watchdog0)

int main(void)
{
	const struct device *const wdt = DEVICE_DT_GET(WDT_NODE);

	return device_is_ready(wdt) ? 0 : -ENODEV;
}
