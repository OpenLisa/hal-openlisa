# OpenLISA GPIO Loopback Smoke Test

This Zephyr app validates GPIO polling and edge interrupt handling on real
hardware.

Default ARCS wiring:

- `GPIOA4` is the output pin.
- `GPIOA5` is the input pin.
- Connect `GPIOA4` to `GPIOA5` before running the test.

Build:

```sh
west build -p always -b listenai_arcs_evb modules/hal/openlisa/tests/zephyr/gpio_loopback -d build/openlisa_arcs_gpio_loopback
```

The selected pins live in `boards/listenai_arcs_evb.overlay`; use a custom
overlay if the board revision exposes a different loopback pair.
