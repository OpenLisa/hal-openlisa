/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_WATCHDOG_H
#define OPENLISA_WATCHDOG_H

#include <stdbool.h>
#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_WDT_WRITE_ENABLE_KEY 0x5aa5U
#define OPENLISA_WDT_RESTART_KEY 0xcafeU

#define OPENLISA_WDT_CTRL_ENABLE (1U << 0)
#define OPENLISA_WDT_CTRL_CLOCK_APB (1U << 1)
#define OPENLISA_WDT_CTRL_INTERRUPT_ENABLE (1U << 2)
#define OPENLISA_WDT_CTRL_RESET_ENABLE (1U << 3)
#define OPENLISA_WDT_CTRL_INTERRUPT_TIME_SHIFT 4U
#define OPENLISA_WDT_CTRL_INTERRUPT_TIME_MASK (0xfU << 4)
#define OPENLISA_WDT_CTRL_RESET_TIME_SHIFT 8U
#define OPENLISA_WDT_CTRL_RESET_TIME_MASK (0x7U << 8)

#define OPENLISA_WDT_STATUS_INTERRUPT_EXPIRED (1U << 0)

#define OPENLISA_AON_WDT_CTRL_START (1U << 0)
#define OPENLISA_AON_WDT_CTRL_STOP (1U << 2)
#define OPENLISA_AON_WDT_CTRL_RELOAD (1U << 4)
#define OPENLISA_AON_WDT_CTRL_ENABLED (1U << 5)
#define OPENLISA_AON_WDT_CTRL_STOP_PROTECTED (1U << 7)

#define OPENLISA_AON_WDT_IRQ_CLEAR 1U
#define OPENLISA_AON_WDT_LOAD_VALUE_MASK 0xffffffU
#define OPENLISA_AON_WDT_STOP_PROTECT_LOCK 0xdeadfaceU
#define OPENLISA_AON_WDT_STOP_PROTECT_RELEASE 0xbabebeefU
#define OPENLISA_AON_WDT_START_PROTECT_LOCK 0xbadbee01U
#define OPENLISA_AON_WDT_START_PROTECT_RELEASE 0xbadbee00U

enum openlisa_wdt_clock_source {
	OPENLISA_WDT_CLOCK_32K = 0,
	OPENLISA_WDT_CLOCK_APB = 1,
};

enum openlisa_wdt_reset_time {
	OPENLISA_WDT_RESET_TIME_2_7 = 0,
	OPENLISA_WDT_RESET_TIME_2_8 = 1,
	OPENLISA_WDT_RESET_TIME_2_9 = 2,
	OPENLISA_WDT_RESET_TIME_2_10 = 3,
	OPENLISA_WDT_RESET_TIME_2_11 = 4,
	OPENLISA_WDT_RESET_TIME_2_12 = 5,
	OPENLISA_WDT_RESET_TIME_2_13 = 6,
	OPENLISA_WDT_RESET_TIME_2_14 = 7,
};

enum openlisa_wdt_interrupt_time {
	OPENLISA_WDT_INTERRUPT_TIME_2_6 = 0,
	OPENLISA_WDT_INTERRUPT_TIME_2_8 = 1,
	OPENLISA_WDT_INTERRUPT_TIME_2_10 = 2,
	OPENLISA_WDT_INTERRUPT_TIME_2_11 = 3,
	OPENLISA_WDT_INTERRUPT_TIME_2_12 = 4,
	OPENLISA_WDT_INTERRUPT_TIME_2_13 = 5,
	OPENLISA_WDT_INTERRUPT_TIME_2_14 = 6,
	OPENLISA_WDT_INTERRUPT_TIME_2_15 = 7,
	OPENLISA_WDT_INTERRUPT_TIME_2_17 = 8,
	OPENLISA_WDT_INTERRUPT_TIME_2_19 = 9,
	OPENLISA_WDT_INTERRUPT_TIME_2_21 = 10,
	OPENLISA_WDT_INTERRUPT_TIME_2_23 = 11,
	OPENLISA_WDT_INTERRUPT_TIME_2_25 = 12,
	OPENLISA_WDT_INTERRUPT_TIME_2_27 = 13,
	OPENLISA_WDT_INTERRUPT_TIME_2_29 = 14,
	OPENLISA_WDT_INTERRUPT_TIME_2_31 = 15,
};

struct openlisa_wdt_config {
	enum openlisa_wdt_clock_source clock_source;
	enum openlisa_wdt_interrupt_time interrupt_time;
	enum openlisa_wdt_reset_time reset_time;
	bool interrupt_enable;
	bool reset_enable;
};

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
int32_t openlisa_wdt_configure(volatile struct openlisa_wdt_regs *regs,
			       const struct openlisa_wdt_config *config);
int32_t openlisa_wdt_enable(volatile struct openlisa_wdt_regs *regs);
int32_t openlisa_wdt_refresh(volatile struct openlisa_wdt_regs *regs);
bool openlisa_wdt_is_enabled(
	volatile const struct openlisa_wdt_regs *regs);
uint32_t openlisa_wdt_get_status(
	volatile const struct openlisa_wdt_regs *regs);
uint32_t openlisa_wdt_interrupt_time_exponent(
	enum openlisa_wdt_interrupt_time value);
uint32_t openlisa_wdt_reset_time_exponent(
	enum openlisa_wdt_reset_time value);
int32_t openlisa_wdt_select_interrupt_time(
	uint32_t clock_hz, uint32_t timeout_ms,
	enum openlisa_wdt_interrupt_time *value);
int32_t openlisa_wdt_select_reset_time(
	uint32_t clock_hz, uint32_t timeout_ms,
	enum openlisa_wdt_reset_time *value);
int32_t openlisa_aon_wdt_disable(volatile struct openlisa_aon_wdt_regs *regs,
				 uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_WATCHDOG_H */
