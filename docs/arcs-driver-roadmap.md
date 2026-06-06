# ARCS Driver Roadmap

This roadmap keeps ARCS driver work focused while preserving OpenLISA as a
clean HAL plus RTOS integration layer.

## Direction

- ARCS is the first bring-up target.
- VenusA stays supported where shared infrastructure already exists, but new
  peripheral migration should land for ARCS first.
- HAL code remains small and RTOS-neutral. Zephyr and future NuttX wrappers own
  device models, devicetree, Kconfig, callbacks, locks, and framework return
  codes.
- Each driver should start with host-testable register helpers before adding an
  RTOS wrapper.

## Current ARCS Status

| Area | Status | Notes |
| --- | --- | --- |
| Boot image | Working | Direct application boot on hart 0. |
| System timer | Working | Zephyr kernel clock builds for ARCS. |
| UART polling | Working | Console runs at 115200 baud. |
| GPIO basic I/O | In progress | HAL helpers, Zephyr binding, and Zephyr wrapper are present. |

## Driver Order

1. GPIO basic I/O and interrupt callbacks.
2. IOMUX and pin configuration helpers.
3. Clock/reset control needed by shared peripheral drivers.
4. Timers and watchdogs.
5. I2C, SPI, and UART interrupt-driven extensions.
6. DMA and DMA-backed peripheral paths.
7. Flash, SD/MMC, and persistent storage support.
8. ADC, audio, sensor, and display-oriented peripherals.
9. Crypto, TRNG, efuse, mailbox, and power-management blocks.

## Acceptance Criteria

Each migrated driver slice should include:

- A public HAL header under `include/openlisa/` when the logic is reusable.
- Register helpers under `src/` or SoC-specific code under `soc/arcs/`.
- Host tests for register layout, parameter validation, and encoding.
- Zephyr binding and driver wrapper when Zephyr support is added.
- Build verification for `listenai_arcs_evb`.
- Documentation updates when public APIs, boot flow, build flow, or behavior
  changes.
