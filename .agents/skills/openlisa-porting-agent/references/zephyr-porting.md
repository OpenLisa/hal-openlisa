# Zephyr Porting

## Module

The module entry is `zephyr/module.yml`, which points Zephyr to root
`CMakeLists.txt` and `Kconfig`.

Expected app configuration:

```conf
CONFIG_OPENLISA_HAL=y
CONFIG_OPENLISA_HAL_ARCS=y
```

or:

```conf
CONFIG_OPENLISA_HAL=y
CONFIG_OPENLISA_HAL_VENUSA=y
```

## Zephyr Driver Pattern

- Zephyr drivers live in the Zephyr tree or another Zephyr module driver path.
- The driver owns Zephyr `DEVICE_DT_DEFINE`, devicetree parsing, pinctrl,
  Zephyr error mapping and subsystem API structs.
- The OpenLISA HAL owns low-level register programming and SoC resource tables.
- Use `openlisa_platform_*()` for IRQ, delay and future clock/reset glue.

## Devicetree

Create LISTENAI bindings in Zephyr when a peripheral is surfaced to users.
Keep register addresses and IRQs in devicetree; keep reusable register bit
definitions in OpenLISA.
