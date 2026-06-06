/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_TIMER_H
#define OPENLISA_TIMER_H

#include <stdbool.h>
#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

struct openlisa_systimer_regs {
	volatile uint32_t counter;
	volatile uint32_t reserved0;
	volatile uint32_t compare;
};

uint32_t openlisa_systimer_get_count(
	volatile const struct openlisa_systimer_regs *regs);
int32_t openlisa_systimer_set_compare(
	volatile struct openlisa_systimer_regs *regs,
	uint32_t compare);

#define OPENLISA_DUAL_TIMER_CHANNEL_COUNT 2U

#define OPENLISA_DUAL_TIMER_CTRL_ONESHOT (1U << 0)
#define OPENLISA_DUAL_TIMER_CTRL_SIZE_32BIT (1U << 1)
#define OPENLISA_DUAL_TIMER_CTRL_PRESCALE_SHIFT 2U
#define OPENLISA_DUAL_TIMER_CTRL_PRESCALE_MASK (3U << 2)
#define OPENLISA_DUAL_TIMER_CTRL_INTERRUPT_ENABLE (1U << 5)
#define OPENLISA_DUAL_TIMER_CTRL_PERIODIC (1U << 6)
#define OPENLISA_DUAL_TIMER_CTRL_ENABLE (1U << 7)

#define OPENLISA_DUAL_TIMER_INTERRUPT_STATUS 1U
#define OPENLISA_DUAL_TIMER_INTERRUPT_CLEAR 1U

enum openlisa_dual_timer_channel {
	OPENLISA_DUAL_TIMER_CHANNEL_0 = 0,
	OPENLISA_DUAL_TIMER_CHANNEL_1 = 1,
};

enum openlisa_dual_timer_prescaler {
	OPENLISA_DUAL_TIMER_PRESCALE_1 = 0,
	OPENLISA_DUAL_TIMER_PRESCALE_16 = 1,
	OPENLISA_DUAL_TIMER_PRESCALE_256 = 2,
};

enum openlisa_dual_timer_mode {
	OPENLISA_DUAL_TIMER_MODE_FREE_RUNNING,
	OPENLISA_DUAL_TIMER_MODE_PERIODIC,
	OPENLISA_DUAL_TIMER_MODE_ONE_SHOT,
};

struct openlisa_dual_timer_config {
	enum openlisa_dual_timer_prescaler prescaler;
	enum openlisa_dual_timer_mode mode;
	bool width_32bit;
	bool interrupt_enable;
};

struct openlisa_dual_timer_regs {
	volatile uint32_t load0;
	volatile uint32_t value0;
	volatile uint32_t control0;
	volatile uint32_t int_clear0;
	volatile uint32_t raw_status0;
	volatile uint32_t masked_status0;
	volatile uint32_t bgload0;
	volatile uint32_t reserved0;
	volatile uint32_t load1;
	volatile uint32_t value1;
	volatile uint32_t control1;
	volatile uint32_t int_clear1;
	volatile uint32_t raw_status1;
	volatile uint32_t masked_status1;
	volatile uint32_t bgload1;
};

int32_t openlisa_dual_timer_configure(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel,
	const struct openlisa_dual_timer_config *config);
int32_t openlisa_dual_timer_set_period(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel,
	uint32_t count);
int32_t openlisa_dual_timer_start(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel);
int32_t openlisa_dual_timer_stop(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel);
uint32_t openlisa_dual_timer_get_count(
	volatile const struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel);
uint32_t openlisa_dual_timer_get_raw_status(
	volatile const struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel);
uint32_t openlisa_dual_timer_get_masked_status(
	volatile const struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel);
int32_t openlisa_dual_timer_clear_interrupt(
	volatile struct openlisa_dual_timer_regs *regs,
	enum openlisa_dual_timer_channel channel);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_TIMER_H */
