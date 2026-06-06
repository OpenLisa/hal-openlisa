# OpenLISA hello_world

Standalone bare-metal CMake sample for ARCS and VenusA bring-up. It builds the
OpenLISA HAL, emits a bootable image header, configures UART0 at 115200 8N1, and
prints a hello_world banner.

This sample is not an RTOS port. It is a hardware smoke test for the HAL core and
for boot image tooling before Zephyr or a future NuttX integration is involved.

## Build

```sh
cmake -S samples/hello_world -B build/hello_arcs -DOPENLISA_SOC=arcs
cmake --build build/hello_arcs

cmake -S samples/hello_world -B build/hello_venusa -DOPENLISA_SOC=venusa
cmake --build build/hello_venusa
```

If the RISC-V compiler is not on `PATH`, either set `ZEPHYR_SDK_INSTALL_DIR` or
pass `OPENLISA_TOOLCHAIN_PREFIX`, for example:

```sh
cmake -S samples/hello_world -B build/hello_arcs \
  -DOPENLISA_SOC=arcs \
  -DOPENLISA_TOOLCHAIN_PREFIX=riscv64-zephyr-elf-
```

The build outputs:

- `openlisa_hello_world.elf`
- `openlisa_hello_world.bin`
- `openlisa_hello_world.map`

## Flash

Burn `openlisa_hello_world.bin` at flash offset `0x0`, then open the UART at
115200 baud.
