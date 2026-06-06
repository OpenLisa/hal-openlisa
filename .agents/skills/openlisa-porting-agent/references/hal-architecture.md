# HAL Architecture

## Boundaries

- `include/openlisa/` is the stable public surface for Zephyr and NuttX.
- `src/` contains cross-SoC logic and platform dispatch only.
- `soc/arcs/` and `soc/venusa/` own register definitions, resource tables,
  clock ids and migrated peripheral implementations.
- `port/zephyr/` owns Zephyr APIs such as `SYS_INIT`, `irq_enable`,
  `irq_connect_dynamic`, `k_busy_wait` and future clock-control integration.

## Dependency Rules

Allowed in RTOS-neutral HAL:

- C99 headers such as `stdint.h`, `stdbool.h`, `stddef.h`.
- `openlisa/*` headers.
- SoC-local register and resource headers.

Not allowed in RTOS-neutral HAL:

- `zephyr/*` includes.
- FreeRTOS includes.
- Application-level vendor headers unrelated to hardware control.
- Direct logging or shell APIs from an RTOS.

## Error Codes

Use `OPENLISA_OK` and `OPENLISA_ERROR_*` from `openlisa/types.h` inside HAL.
Map to Zephyr `-errno` values at the Zephyr driver boundary when needed.
