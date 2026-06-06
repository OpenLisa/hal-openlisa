---
name: openlisa-porting-agent
description: >
  OpenLISA HAL / LISTENAI SoC porting assistant. Trigger for work in
  modules/hal/openlisa, Zephyr support for LISTENAI ARCS or VenusA SoCs,
  driver migration from vendor reference sources, RTOS-neutral HAL design,
  or future NuttX reuse.
compatibility: Designed for Codex in zephyrproject/modules/hal/openlisa
allowed-tools: Read Glob Grep Bash
---

# OpenLISA Porting Agent

Always read the project workflow at `.agents/AGENT_WORKFLOW.md` first, then
read `references/index.md`.

## Routing

| Area | Trigger | Read |
| --- | --- | --- |
| HAL architecture | directory layout, public API, RTOS-neutral boundary | `references/hal-architecture.md` |
| Driver migration | UART/SPI/I2C/GPIO/GPT/DMA/PMU/PSRAM/Flash migration | `references/driver-migration.md` |
| Zephyr integration | Kconfig, CMake, devicetree, Zephyr driver wrappers | `references/zephyr-porting.md` |
| Reference source mapping | where ARCS/VenusA source categories live, what to exclude | `references/reference-source-map.md` |

## Rules

- Keep `include/openlisa/` and `soc/*` free of Zephyr-only includes.
- Put Zephyr glue in `port/zephyr/` or Zephyr tree drivers only.
- Preserve upstream SPDX and copyright notices when code is derived from
  reference files.
- Prefer a small migrated driver slice with build verification over a large
  unverified source import.
- When a vendor driver calls platform or FreeRTOS functions, replace the dependency
  with `openlisa_platform_*()` or a clearly named SoC hook.
