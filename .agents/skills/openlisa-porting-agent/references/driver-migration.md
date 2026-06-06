# Driver Migration

For each peripheral, migrate in small slices.

## Checklist

- Read the vendor `Driver_*.h` and matching `driver/<name>/<name>.c`.
- Check `docs/arcs-ip-inventory.md` before implementing a custom driver. If the
  block is a standard IP, evaluate existing Zephyr and future NuttX driver
  models first.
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
4. IOMUX and clock/reset helpers.
5. Timer, starting from the SP804-compatible dual timer block.
6. SPI/I2C polling using Andes IP knowledge where applicable.
7. DMA-backed UART/SPI/I2C.
8. Flash/QSPI and SD/MMC storage paths.
9. USB after PHY, clock and mode-selection details are defined.
10. Wi-Fi/Bluetooth and IPC pieces.

## Standard IP Reuse

- ATCGPIO100, ATCI2C200 and ATCSPI200 should not be treated as unknown custom
  peripherals.
- FTSDC021 and SP804-compatible blocks should be compared against existing RTOS
  driver support before adding new register code.
- MUSB work should separate controller IP support from PHY, clocks, mode
  selection and USB class policy.
- Wireless blocks should stay optional until firmware loading, transport and
  stack ownership are clear.

## Copying Code

Do not bulk-copy a reference driver tree. If a file is derived from reference
source, preserve its SPDX and copyright notice, then remove RTOS-specific
dependencies as part of the same change.
