# OpenLISA GPIO Sample

Standalone bare-metal GPIO sample for OpenLISA HAL bring-up.

For ARCS, the sample configures UART0 at 115200 baud, enables GPIOA, sets PA4
as output and PA5 as input, then checks a PA4-to-PA5 loopback in polling mode.

VenusA builds are kept available for image/startup coverage, but the GPIO pin
map is not enabled in this sample yet.

## Build

```sh
cmake -S samples/peripherals/gpio -B build/gpio_arcs -DOPENLISA_SOC=arcs
cmake --build build/gpio_arcs

cmake -S samples/peripherals/gpio -B build/gpio_venusa -DOPENLISA_SOC=venusa
cmake --build build/gpio_venusa
```

The build outputs:

- `openlisa_gpio_sample.elf`
- `openlisa_gpio_sample.bin`
- `openlisa_gpio_sample.map`

## Flash

Burn `openlisa_gpio_sample.bin` at flash offset `0x0`, then open UART0 at
115200 baud.

For ARCS loopback validation, connect PA4 to PA5 before reset.

Expected ARCS log:

```text
OpenLISA GPIO sample: arcs
Connect PA4 output to PA5 input
GPIO PASS: cycle=0
GPIO PASS: cycle=1
GPIO PASS: cycle=2
GPIO sample complete
```
