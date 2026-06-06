# build-openlisa-hello-world

Build the standalone OpenLISA HAL hello_world sample without Zephyr.

## Commands

```sh
cmake -S samples/hello_world -B build/hello_arcs -DOPENLISA_SOC=arcs
cmake --build build/hello_arcs

cmake -S samples/hello_world -B build/hello_venusa -DOPENLISA_SOC=venusa
cmake --build build/hello_venusa
```

## Expected Result

Both builds generate `openlisa_hello_world.elf`, `openlisa_hello_world.bin`,
and `openlisa_hello_world.map`. The post-build step must patch the image header
and print the detected chip name.
