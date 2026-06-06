# Reference Source Map

## ARCS

- Low-level drivers: SoC driver sources for peripheral implementations.
- Public headers: SoC public driver APIs, register definitions and resource
  declarations.
- Optional blocks: USB and OTA are not part of the initial HAL baseline;
  crypto should stay optional.

Important platform glue dependencies observed in ARCS drivers:

- `register_ISR`, `enable_IRQ`, `disable_IRQ`.
- `__HAL_CRM_*` clock gate macros and `ClockManager`.
- DMA helpers from `dma.h`.
- PM hooks.
- Debug/log/assert helpers.

## VenusA

- Low-level drivers: SoC driver sources for peripheral implementations.
- Public headers: SoC public driver APIs, register definitions and resource
  declarations.
- BSP: cache, timer and architecture support used by low-level bring-up.

VenusA startup, exception vectors, newlib stubs, generic system startup and
debug utilities should stay outside the RTOS-neutral HAL unless a board port
explicitly needs a reusable hardware helper.
