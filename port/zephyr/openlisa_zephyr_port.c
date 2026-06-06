/* SPDX-License-Identifier: Apache-2.0 */

#include <zephyr/init.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>

#include <openlisa/platform.h>

static int32_t openlisa_zephyr_irq_connect(uint32_t irq, uint32_t priority,
					   openlisa_irq_handler_t handler,
					   const void *arg)
{
#if defined(CONFIG_DYNAMIC_INTERRUPTS)
	int vector = irq_connect_dynamic(irq, priority, handler, arg, 0);

	return (vector < 0) ? OPENLISA_ERROR : OPENLISA_OK;
#else
	ARG_UNUSED(irq);
	ARG_UNUSED(priority);
	ARG_UNUSED(handler);
	ARG_UNUSED(arg);

	return OPENLISA_ERROR_UNSUPPORTED;
#endif
}

static void openlisa_zephyr_irq_enable(uint32_t irq)
{
	irq_enable(irq);
}

static void openlisa_zephyr_irq_disable(uint32_t irq)
{
	irq_disable(irq);
}

static openlisa_irq_key_t openlisa_zephyr_irq_lock(void)
{
	return (openlisa_irq_key_t)irq_lock();
}

static void openlisa_zephyr_irq_unlock(openlisa_irq_key_t key)
{
	irq_unlock((unsigned int)key);
}

static void openlisa_zephyr_udelay(uint32_t usec)
{
	k_busy_wait(usec);
}

static const struct openlisa_platform_ops zephyr_platform_ops = {
	.irq_connect = openlisa_zephyr_irq_connect,
	.irq_enable = openlisa_zephyr_irq_enable,
	.irq_disable = openlisa_zephyr_irq_disable,
	.irq_lock = openlisa_zephyr_irq_lock,
	.irq_unlock = openlisa_zephyr_irq_unlock,
	.udelay = openlisa_zephyr_udelay,
};

static int openlisa_zephyr_platform_init(void)
{
	openlisa_platform_set_ops(&zephyr_platform_ops);

	return 0;
}

SYS_INIT(openlisa_zephyr_platform_init, PRE_KERNEL_1,
	 CONFIG_OPENLISA_HAL_ZEPHYR_PORT_INIT_PRIORITY);
