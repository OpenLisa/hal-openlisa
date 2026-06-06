/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_WATCHDOG_H
#define OPENLISA_WATCHDOG_H

#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_WDT_WRITE_ENABLE_KEY 0x5aa5U
#define OPENLISA_WDT_RESTART_KEY 0xcafeU

#define OPENLISA_WDT_CTRL_ENABLE (1U << 0)

#define OPENLISA_AON_WDT_CTRL_START (1U << 0)
#define OPENLISA_AON_WDT_CTRL_STOP (1U << 2)
#define OPENLISA_AON_WDT_CTRL_RELOAD (1U << 4)
#define OPENLISA_AON_WDT_CTRL_ENABLED (1U << 5)
#define OPENLISA_AON_WDT_CTRL_STOP_PROTECTED (1U << 7)

#define OPENLISA_AON_WDT_IRQ_CLEAR 1U
#define OPENLISA_AON_WDT_STOP_PROTECT_LOCK 0xdeadfaceU
#define OPENLISA_AON_WDT_STOP_PROTECT_RELEASE 0xbabebeefU

struct openlisa_wdt_regs {
	volatile uint32_t idrev;
	volatile uint32_t reserved0[3];
	volatile uint32_t ctrl;
	volatile uint32_t restart;
	volatile uint32_t wren;
	volatile uint32_t status;
};

struct openlisa_aon_wdt_regs {
	volatile uint32_t ctrl;
	volatile uint32_t stop_protect;
	volatile uint32_t other_protect;
	volatile uint32_t reset_pmu_enable;
	volatile uint32_t load_value;
	volatile uint32_t irq_clear;
	volatile uint32_t irq_cause;
};

int32_t openlisa_wdt_disable(volatile struct openlisa_wdt_regs *regs);
int32_t openlisa_wdt_refresh(volatile struct openlisa_wdt_regs *regs);
int32_t openlisa_aon_wdt_disable(volatile struct openlisa_aon_wdt_regs *regs,
				 uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_WATCHDOG_H */
