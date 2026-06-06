# hal-openlisa

RTOS-neutral HAL module for LISTENAI SoC series. The same low-level HAL is
intended to be consumed by Zephyr first and by NuttX later.

## Supported SoCs Series

- Listenai ARCS Series
- Listenai VenusA Series

## Reference Sources

Driver migration should use externally provided vendor reference sources. Do
not commit local machine paths or product-specific source-tree locations into
this HAL module.

## Layout

- `include/openlisa/`: public RTOS-neutral HAL interfaces.
- `src/`: common HAL and platform dispatch code.
- `soc/arcs/`: ARCS-specific register and driver implementation.
- `soc/venusa/`: VenusA-specific register and driver implementation.
- `port/zephyr/`: Zephyr glue for interrupts, timing and future clock/reset
  integration.
- `.agents/`: local agent rules for future driver migration work.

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
