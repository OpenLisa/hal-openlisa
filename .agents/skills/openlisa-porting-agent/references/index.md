# OpenLISA Porting Index

OpenLISA splits LISTENAI SoC support into three layers:

1. Public HAL API in `include/openlisa/`.
2. SoC-specific implementation in `soc/arcs/` and `soc/venusa/`.
3. RTOS glue in `port/<rtos>/` or the RTOS driver tree.

Before implementation work, follow `.agents/AGENT_WORKFLOW.md`: discuss and
evaluate new requirements, plan the work, add or update tests first, implement,
self-review, then run the relevant validation commands from `.agents/commands/`.

Use this order for real work:

1. Identify the reference source and public header for the peripheral.
2. List hardware dependencies: registers, IRQs, clocks, DMA, PM, cache.
3. List software dependencies: platform macros, FreeRTOS calls, logging, asserts,
   allocation, critical sections.
4. Move hardware behavior into `soc/<family>/`.
5. Replace software dependencies with `openlisa_platform_*()` or a narrow hook.
6. Add a Zephyr wrapper only after the HAL layer is buildable by itself.

Reference source categories are documented in `reference-source-map.md`.
