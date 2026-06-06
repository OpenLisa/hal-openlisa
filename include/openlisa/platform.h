/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_PLATFORM_H
#define OPENLISA_PLATFORM_H

#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*openlisa_irq_handler_t)(const void *arg);
typedef uintptr_t openlisa_irq_key_t;

struct openlisa_platform_ops {
	int32_t (*irq_connect)(uint32_t irq, uint32_t priority,
			       openlisa_irq_handler_t handler,
			       const void *arg);
	void (*irq_enable)(uint32_t irq);
	void (*irq_disable)(uint32_t irq);
	openlisa_irq_key_t (*irq_lock)(void);
	void (*irq_unlock)(openlisa_irq_key_t key);
	void (*udelay)(uint32_t usec);
	int32_t (*clock_enable)(uint32_t clock_id);
	int32_t (*clock_disable)(uint32_t clock_id);
};

void openlisa_platform_set_ops(const struct openlisa_platform_ops *ops);
const struct openlisa_platform_ops *openlisa_platform_get_ops(void);

int32_t openlisa_platform_irq_connect(uint32_t irq, uint32_t priority,
				      openlisa_irq_handler_t handler,
				      const void *arg);
void openlisa_platform_irq_enable(uint32_t irq);
void openlisa_platform_irq_disable(uint32_t irq);
openlisa_irq_key_t openlisa_platform_irq_lock(void);
void openlisa_platform_irq_unlock(openlisa_irq_key_t key);
void openlisa_platform_udelay(uint32_t usec);
int32_t openlisa_platform_clock_enable(uint32_t clock_id);
int32_t openlisa_platform_clock_disable(uint32_t clock_id);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_PLATFORM_H */
