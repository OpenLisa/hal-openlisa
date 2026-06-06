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
- Standard IP blocks should reuse proven RTOS driver models where possible.
  See `docs/arcs-ip-inventory.md` for known IP origins and reuse guidance.

## Current ARCS Status

| Area | Status | Notes |
| --- | --- | --- |
| Boot image | Working | Direct application boot on hart 0. |
| System timer | Working | Zephyr kernel clock builds for ARCS. |
| UART polling | Working | Console runs at 115200 baud. |
| GPIO basic I/O | Build-verified | HAL helpers, Zephyr binding, and Zephyr wrapper are present. |
| GPIO interrupt callbacks | Build-verified | Loopback smoke app validates polling and rising-edge callbacks on hardware. |
| IOMUX helper | Build-verified | Function select and pull mode helpers are covered by host tests. |
| Clock gate helper | Build-verified | PERI clock gate helper is covered by host tests and used by GPIO. |

## Driver Order

1. Finish GPIO hardware smoke validation on ARCS boards.
2. Add reset helper coverage needed by shared peripheral drivers.
3. Timers and watchdogs, starting with SP804-compatible dual timer behavior.
4. Andes IP wrappers for I2C and SPI, plus UART interrupt-driven extensions.
5. DMA and DMA-backed peripheral paths.
6. ATCSPI200-derived flash/QSPI paths and Faraday SD/MMC support.
7. USB MUSB integration after clocks, PHY, and mode selection are clear.
8. ADC, audio, sensor, and display-oriented peripherals.
9. Crypto, TRNG, efuse, mailbox, and power-management blocks.
10. Wireless blocks after transport, firmware loading, and stack boundaries are
    explicitly defined.

## Acceptance Criteria

Each migrated driver slice should include:

- A public HAL header under `include/openlisa/` when the logic is reusable.
- Register helpers under `src/` or SoC-specific code under `soc/arcs/`.
- Host tests for register layout, parameter validation, and encoding.
- Zephyr binding and driver wrapper when Zephyr support is added.
- Build verification for `listenai_arcs_evb`.
- Documentation updates when public APIs, boot flow, build flow, or behavior
  changes.
