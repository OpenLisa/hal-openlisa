/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_MMIO_H
#define OPENLISA_MMIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline uint32_t openlisa_read32(uintptr_t addr)
{
	return *(volatile uint32_t *)addr;
}

static inline void openlisa_write32(uint32_t value, uintptr_t addr)
{
	*(volatile uint32_t *)addr = value;
}

static inline void openlisa_set_bits32(uintptr_t addr, uint32_t mask)
{
	openlisa_write32(openlisa_read32(addr) | mask, addr);
}

static inline void openlisa_clear_bits32(uintptr_t addr, uint32_t mask)
{
	openlisa_write32(openlisa_read32(addr) & ~mask, addr);
}

static inline void openlisa_update_bits32(uintptr_t addr, uint32_t mask,
					  uint32_t value)
{
	uint32_t reg = openlisa_read32(addr);

	reg &= ~mask;
	reg |= value & mask;
	openlisa_write32(reg, addr);
}

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_MMIO_H */
