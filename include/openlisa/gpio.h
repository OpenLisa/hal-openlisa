/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_GPIO_H
#define OPENLISA_GPIO_H

#include <stdbool.h>
#include <stdint.h>

#include <openlisa/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_GPIO_CFG_PULL (1U << 31)
#define OPENLISA_GPIO_CFG_INTR (1U << 30)
#define OPENLISA_GPIO_CFG_DEBOUNCE (1U << 29)
#define OPENLISA_GPIO_CFG_CHANNEL_NUM_MASK 0x3fU

#define OPENLISA_GPIO_DEBOUNCE_CTRL_PRESCALE_MASK 0xffU
#define OPENLISA_GPIO_DEBOUNCE_CTRL_CLK_PCLK (1U << 31)

#define OPENLISA_GPIO_INTR_MODE_BITS 3U
#define OPENLISA_GPIO_INTR_MODE_MASK 0x7U

struct openlisa_gpio_regs {
	volatile uint32_t idrev;
	volatile uint32_t reserved0[3];
	volatile uint32_t cfg;
	volatile uint32_t reserved1[3];
	volatile uint32_t data_in;
	volatile uint32_t data_out;
	volatile uint32_t channel_dir;
	volatile uint32_t data_out_clear;
	volatile uint32_t data_out_set;
	volatile uint32_t reserved2[3];
	volatile uint32_t pull_enable;
	volatile uint32_t pull_type;
	volatile uint32_t reserved3[2];
	volatile uint32_t intr_enable;
	volatile uint32_t intr_mode[4];
	volatile uint32_t intr_status;
	volatile uint32_t reserved4[2];
	volatile uint32_t debounce_enable;
	volatile uint32_t debounce_ctrl;
};

enum openlisa_gpio_direction {
	OPENLISA_GPIO_DIRECTION_INPUT,
	OPENLISA_GPIO_DIRECTION_OUTPUT,
};

enum openlisa_gpio_pull {
	OPENLISA_GPIO_PULL_NONE,
	OPENLISA_GPIO_PULL_UP,
	OPENLISA_GPIO_PULL_DOWN,
};

enum openlisa_gpio_interrupt_mode {
	OPENLISA_GPIO_INTERRUPT_NONE = 0,
	OPENLISA_GPIO_INTERRUPT_HIGH_LEVEL = 2,
	OPENLISA_GPIO_INTERRUPT_LOW_LEVEL = 3,
	OPENLISA_GPIO_INTERRUPT_FALLING_EDGE = 5,
	OPENLISA_GPIO_INTERRUPT_RISING_EDGE = 6,
	OPENLISA_GPIO_INTERRUPT_BOTH_EDGES = 7,
};

struct openlisa_gpio_config {
	enum openlisa_gpio_direction direction;
	enum openlisa_gpio_pull pull;
	bool output_init;
	bool output_value;
	bool debounce;
};

uint32_t openlisa_gpio_pin_mask_from_count(uint32_t pin_count);
int32_t openlisa_gpio_pin_mask(uint32_t pin, uint32_t pin_count,
			       uint32_t *mask);
int32_t openlisa_gpio_configure_pin(volatile struct openlisa_gpio_regs *regs,
				    uint32_t pin, uint32_t pin_count,
				    const struct openlisa_gpio_config *cfg);
int32_t openlisa_gpio_set_direction(volatile struct openlisa_gpio_regs *regs,
				    uint32_t mask,
				    enum openlisa_gpio_direction direction);
int32_t openlisa_gpio_set_pull(volatile struct openlisa_gpio_regs *regs,
			       uint32_t mask, enum openlisa_gpio_pull pull);
uint32_t openlisa_gpio_port_get_raw(volatile const struct openlisa_gpio_regs *regs);
uint32_t openlisa_gpio_port_get_output(volatile const struct openlisa_gpio_regs *regs);
int32_t openlisa_gpio_port_set_masked_raw(volatile struct openlisa_gpio_regs *regs,
					  uint32_t mask, uint32_t value);
int32_t openlisa_gpio_port_set_bits_raw(volatile struct openlisa_gpio_regs *regs,
					uint32_t mask);
int32_t openlisa_gpio_port_clear_bits_raw(volatile struct openlisa_gpio_regs *regs,
					  uint32_t mask);
int32_t openlisa_gpio_port_toggle_bits(volatile struct openlisa_gpio_regs *regs,
				       uint32_t mask);
int32_t openlisa_gpio_configure_interrupt(
	volatile struct openlisa_gpio_regs *regs,
	uint32_t pin,
	uint32_t pin_count,
	enum openlisa_gpio_interrupt_mode mode);
void openlisa_gpio_disable_interrupts(volatile struct openlisa_gpio_regs *regs,
				      uint32_t mask);
uint32_t openlisa_gpio_interrupt_status(
	volatile const struct openlisa_gpio_regs *regs);
void openlisa_gpio_clear_interrupts(volatile struct openlisa_gpio_regs *regs,
				   uint32_t mask);
int32_t openlisa_gpio_set_debounce(volatile struct openlisa_gpio_regs *regs,
				   uint32_t mask, bool enable);
int32_t openlisa_gpio_set_debounce_clock(volatile struct openlisa_gpio_regs *regs,
					 bool use_pclk, uint8_t prescale);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_GPIO_H */
