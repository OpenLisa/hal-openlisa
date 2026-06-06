# hal-openlisa

OpenLISA is a reusable low-level HAL workspace for LISTENAI SoC series. Its
scope is broader than a single RTOS module:

- RTOS-neutral HAL library for register-level drivers and SoC helpers.
- Standalone bare-metal samples for early hardware bring-up.
- RTOS adapter and driver layers for Zephyr now and NuttX later.

## Supported SoCs Series

- Listenai ARCS Series
- Listenai VenusA Series

## Project Model

The project is split into three layers:

- **HAL core**: `include/openlisa/`, `src/`, and `soc/`. This layer must stay
  RTOS-neutral and must not call Zephyr, NuttX, or board application APIs.
- **Standalone samples**: `samples/`. These are small bare-metal programs used
  to validate image layout, startup, clocks, pinmux, and polling drivers before
  an RTOS is involved.
- **RTOS integration**: `port/`, `zephyr/`, and `dts/`. These layers translate
  RTOS APIs and devicetree or board configuration into HAL calls.

See [docs/architecture.md](docs/architecture.md) for ownership boundaries,
[docs/development.md](docs/development.md) for development and verification
rules, and [docs/arcs-driver-roadmap.md](docs/arcs-driver-roadmap.md) for the
ARCS-first driver migration order. Known ARCS IP origins and reuse guidance are
tracked in [docs/arcs-ip-inventory.md](docs/arcs-ip-inventory.md).

## Layout

| Path | Role |
| --- | --- |
| `include/openlisa/` | Public RTOS-neutral HAL interfaces. |
| `src/` | Common HAL implementation and platform dispatch. |
| `soc/arcs/` | ARCS-specific HAL implementation. |
| `soc/venusa/` | VenusA-specific HAL implementation. |
| `samples/hello_world/` | Standalone bare-metal CMake sample for UART and boot bring-up. |
| `samples/peripherals/gpio/` | Standalone bare-metal GPIO loopback sample. |
| `tools/` | Host tools used by HAL build flows. |
| `port/zephyr/` | Zephyr platform glue used by HAL code. |
| `zephyr/` | Zephyr module integration and drivers. |
| `dts/` | Devicetree bindings used by RTOS integrations. |
| `tests/` | Host and Zephyr-facing HAL tests. |
| `.agents/` | Local agent rules and reusable command docs. |

Future NuttX integration should use the same split: RTOS glue under `port/`
and RTOS driver entry points under a dedicated integration directory, while
shared register logic remains in the HAL core.

## Zephyr Integration

Enable `CONFIG_OPENLISA_HAL` and select one SoC family:

```conf
CONFIG_OPENLISA_HAL=y
CONFIG_OPENLISA_HAL_ARCS=y
```

or:

```conf
CONFIG_OPENLISA_HAL=y
CONFIG_OPENLISA_HAL_VENUSA=y
```

The HAL should not call Zephyr APIs directly from SoC driver code. Use
`openlisa_platform_*()` wrappers so the same driver can be reused by NuttX.

Current Zephyr coverage includes ARCS boot, system timer through HAL helpers,
UART polling, GPIO basic I/O, GPIO interrupt callbacks, GPIO clock/IOMUX setup,
and an ARCS watchdog build smoke path. New peripheral work should land for ARCS
first, then be extended to VenusA when the shared HAL shape is stable.

## Standalone Sample

Build the RTOS-free UART hello_world sample with plain CMake:

```sh
cmake -S samples/hello_world -B build/hello_arcs -DOPENLISA_SOC=arcs
cmake --build build/hello_arcs

cmake -S samples/hello_world -B build/hello_venusa -DOPENLISA_SOC=venusa
cmake --build build/hello_venusa
```

The output binary is `openlisa_hello_world.bin` in the selected build
directory. Flash it at offset `0x0` and use a 115200 baud UART terminal.

Build the RTOS-free GPIO peripheral sample with plain CMake:

```sh
cmake -S samples/peripherals/gpio -B build/gpio_arcs -DOPENLISA_SOC=arcs
cmake --build build/gpio_arcs
```

The ARCS GPIO sample drives PA4 and samples PA5. Connect PA4 to PA5 before
flashing `openlisa_gpio_sample.bin` at offset `0x0`.

## Verification

Common checks:

```sh
cmake -S . -B build/host-tests -DOPENLISA_ENABLE_TESTS=ON
cmake --build build/host-tests
ctest --test-dir build/host-tests --output-on-failure
```

Reusable command recipes are stored in `.agents/commands/`.

ARCS GPIO loopback smoke test:

```sh
west build -p always -b listenai_arcs_evb tests/zephyr/gpio_loopback -d build/openlisa_arcs_gpio_loopback
```

The default overlay drives `GPIOA4` and samples `GPIOA5`; connect `GPIOA4` to
`GPIOA5` or provide a board-specific overlay with another accessible pin pair.

ARCS watchdog build smoke test:

```sh
west build -p always -b listenai_arcs_evb tests/zephyr/watchdog_smoke -d build/openlisa_arcs_wdt_smoke
```

The watchdog smoke test enables the devicetree node and compiles the Zephyr
driver, but does not start the watchdog timeout.

ARCS timer/watchdog hardware validation:

```sh
west build -p always -b listenai_arcs_evb tests/zephyr/timer_watchdog_hw -d build/openlisa_arcs_timer_wdt_hw
```

This validation image checks Zephyr system timer sleep/cycle progress, feeds the
watchdog several times, then intentionally stops feeding it to verify hardware
reset. Flash a non-watchdog image after the capture to stop the reset loop.

## Source Hygiene

Driver migration may use externally provided reference material, but committed
files must not include local absolute paths or reference-tree names. Keep
documentation, tests, and sample commands reproducible from this repository.
