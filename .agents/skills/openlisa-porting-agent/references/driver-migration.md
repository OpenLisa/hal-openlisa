# Driver Migration

For each peripheral, migrate in small slices.

## Checklist

- Read the vendor `Driver_*.h` and matching `driver/<name>/<name>.c`.
- Identify resource structs: base address, IRQ number, DMA request, clock gate.
- Identify platform glue calls such as `register_ISR`, `enable_IRQ`,
  `__HAL_CRM_*`, PM hooks, assert/log calls and FreeRTOS critical sections.
- Keep the hardware algorithm and register programming in `soc/<family>/`.
- Replace platform glue with `openlisa_platform_*()` or a new narrow OpenLISA hook.
- Add a Zephyr driver wrapper only after the HAL object builds cleanly.

## First Peripheral Order

Recommended bring-up order:

1. UART console or polling UART.
2. GPIO without interrupts.
3. GPIO interrupts.
4. Timer.
5. SPI/I2C polling.
6. DMA-backed UART/SPI/I2C.
7. Flash/PSRAM/PM.
8. Wi-Fi/Bluetooth and IPC pieces.

## Copying Code

Do not bulk-copy a reference driver tree. If a file is derived from reference
source, preserve its SPDX and copyright notice, then remove RTOS-specific
dependencies as part of the same change.
