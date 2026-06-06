# build-openlisa-gpio-sample

Build the standalone OpenLISA HAL GPIO peripheral sample without Zephyr.

## Commands

```sh
cmake -S samples/peripherals/gpio -B build/gpio_arcs -DOPENLISA_SOC=arcs
cmake --build build/gpio_arcs

cmake -S samples/peripherals/gpio -B build/gpio_venusa -DOPENLISA_SOC=venusa
cmake --build build/gpio_venusa
```

## Expected Result

Both builds generate `openlisa_gpio_sample.elf`,
`openlisa_gpio_sample.bin`, and `openlisa_gpio_sample.map`. The post-build step
must patch the image header and print the detected chip name.

For ARCS hardware validation, connect PA4 to PA5, flash the ARCS binary at
offset `0x0`, and capture UART0 at 115200 baud.
