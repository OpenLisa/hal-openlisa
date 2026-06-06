/* SPDX-License-Identifier: Apache-2.0 */

#include <openlisa/platform.h>

static const struct openlisa_platform_ops *platform_ops;

void openlisa_platform_set_ops(const struct openlisa_platform_ops *ops)
{
	platform_ops = ops;
}

const struct openlisa_platform_ops *openlisa_platform_get_ops(void)
{
	return platform_ops;
}

int32_t openlisa_platform_irq_connect(uint32_t irq, uint32_t priority,
				      openlisa_irq_handler_t handler,
				      const void *arg)
{
	if ((platform_ops == NULL) || (platform_ops->irq_connect == NULL)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	return platform_ops->irq_connect(irq, priority, handler, arg);
}

void openlisa_platform_irq_enable(uint32_t irq)
{
	if ((platform_ops != NULL) && (platform_ops->irq_enable != NULL)) {
		platform_ops->irq_enable(irq);
	}
}

void openlisa_platform_irq_disable(uint32_t irq)
{
	if ((platform_ops != NULL) && (platform_ops->irq_disable != NULL)) {
		platform_ops->irq_disable(irq);
	}
}

openlisa_irq_key_t openlisa_platform_irq_lock(void)
{
	if ((platform_ops == NULL) || (platform_ops->irq_lock == NULL)) {
		return 0;
	}

	return platform_ops->irq_lock();
}

void openlisa_platform_irq_unlock(openlisa_irq_key_t key)
{
	if ((platform_ops != NULL) && (platform_ops->irq_unlock != NULL)) {
		platform_ops->irq_unlock(key);
	}
}

void openlisa_platform_udelay(uint32_t usec)
{
	if ((platform_ops != NULL) && (platform_ops->udelay != NULL)) {
		platform_ops->udelay(usec);
	}
}

int32_t openlisa_platform_clock_enable(uint32_t clock_id)
{
	if ((platform_ops == NULL) || (platform_ops->clock_enable == NULL)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	return platform_ops->clock_enable(clock_id);
}

int32_t openlisa_platform_clock_disable(uint32_t clock_id)
{
	if ((platform_ops == NULL) || (platform_ops->clock_disable == NULL)) {
		return OPENLISA_ERROR_UNSUPPORTED;
	}

	return platform_ops->clock_disable(clock_id);
}
