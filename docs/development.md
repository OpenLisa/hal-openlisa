# OpenLISA Development Guide

This document defines how to develop OpenLISA as a reusable HAL plus RTOS
integration workspace.

## Workflow

1. Clarify the target layer: HAL core, standalone sample, Zephyr integration,
   or future NuttX integration.
2. Assess feasibility, boundary, and hardware risk before large changes.
3. Add or update tests first when the change touches reusable logic.
4. Implement the smallest layer-appropriate change.
5. Run the relevant verification commands.
6. Review for correctness, compatibility, maintainability, and style.
7. Commit one reviewable intent at a time.

## Change Checklist

Before committing, check:

- Public HAL APIs remain RTOS-neutral.
- RTOS-specific logic stays in `port/`, `zephyr/`, or future RTOS integration
  paths.
- Standalone sample code does not become an implicit public HAL API.
- Documentation is updated for layout, build flow, or behavior changes.
- No local absolute paths or reference-tree names are committed.
- Tests or hardware smoke checks are recorded in the final summary.

## Verification Matrix

Use the narrowest check that covers the changed behavior, then expand when a
change touches shared logic.

| Change Type | Recommended Checks |
| --- | --- |
| HAL register logic | Host CTest through `OPENLISA_ENABLE_TESTS=ON`. |
| GPIO wrapper or binding | Host GPIO/clock/IOMUX tests plus ARCS Zephyr `hello_world` and GPIO loopback builds. |
| UART polling wrapper | Host UART tests plus Zephyr UART polling sample. |
| Timer or watchdog HAL | Host timer/watchdog tests plus Zephyr `hello_world` builds for supported boards. |
| Zephyr watchdog wrapper | Host watchdog tests plus ARCS watchdog smoke build. |
| Standalone sample | Build `samples/hello_world` and relevant `samples/peripherals/*` samples for `arcs` and `venusa`; flash hardware when available. |
| Image header tooling | Python syntax check and binary comparison against the reference algorithm. |
| Zephyr integration | Build Zephyr `hello_world` for both supported boards. |
| Documentation only | `git diff --check` and source hygiene scan. |

## Common Commands

Host tests:

```sh
cmake -S . -B build/host-tests -DOPENLISA_ENABLE_TESTS=ON
cmake --build build/host-tests
ctest --test-dir build/host-tests --output-on-failure
```

Standalone hello_world:

```sh
cmake -S samples/hello_world -B build/hello_arcs -DOPENLISA_SOC=arcs
cmake --build build/hello_arcs

cmake -S samples/hello_world -B build/hello_venusa -DOPENLISA_SOC=venusa
cmake --build build/hello_venusa
```

Standalone GPIO sample:

```sh
cmake -S samples/peripherals/gpio -B build/gpio_arcs -DOPENLISA_SOC=arcs
cmake --build build/gpio_arcs

cmake -S samples/peripherals/gpio -B build/gpio_venusa -DOPENLISA_SOC=venusa
cmake --build build/gpio_venusa
```

Reusable command recipes live under `.agents/commands/`.

ARCS GPIO loopback smoke test:

```sh
west build -p always -b listenai_arcs_evb tests/zephyr/gpio_loopback -d build/openlisa_arcs_gpio_loopback
```

Default wiring is `GPIOA4` output to `GPIOA5` input. Override
`out-gpios`/`in-gpios` in an overlay when using another board revision or
fixture.

ARCS watchdog build smoke test:

```sh
west build -p always -b listenai_arcs_evb tests/zephyr/watchdog_smoke -d build/openlisa_arcs_wdt_smoke
```

The smoke application checks that the watchdog device can be instantiated. It
does not call `wdt_setup()`, so it does not intentionally reset the board.

ARCS timer/watchdog hardware validation:

```sh
west build -p always -b listenai_arcs_evb tests/zephyr/timer_watchdog_hw -d build/openlisa_arcs_timer_wdt_hw
```

This image performs real watchdog reset validation. After recording the UART
log, flash a normal non-watchdog image so the board does not stay in a reset
loop.

## ARCS Driver Focus

ARCS is the first target for full peripheral migration. Keep each driver slice
small enough to review and verify, and follow the order in
`docs/arcs-driver-roadmap.md` unless hardware bring-up exposes a higher-priority
dependency.

## Commit Policy

- Use Conventional Commits.
- Prefer Chinese commit messages for local collaboration.
- Keep one functional intent per commit.
- Do not mix unrelated formatting, documentation, tests, and behavior changes
  unless they are required for the same intent.

## Documentation Policy

Update docs when changing:

- Directory layout or layer ownership.
- Public HAL APIs.
- Boot image layout or image patching.
- Build commands, flash commands, or sample behavior.
- RTOS integration requirements.
