# OpenLISA Architecture

OpenLISA is maintained as a HAL library plus integration workspace. The same
register-level code should support standalone bring-up samples, Zephyr drivers,
and future NuttX drivers.

## Layer Model

### HAL Core

Owned paths:

- `include/openlisa/`
- `src/`
- `soc/arcs/`
- `soc/venusa/`

Rules:

- Keep APIs RTOS-neutral.
- Use fixed-width integer types and explicit register structures.
- Access platform services through `openlisa_platform_*()` wrappers.
- Do not include Zephyr, NuttX, board application, or sample-only headers.
- Put shared register logic here before adding RTOS-specific wrappers.

### Standalone Samples

Owned paths:

- `samples/`
- sample-local linker scripts and startup files

Purpose:

- Validate image headers and boot flow before an RTOS starts.
- Validate low-level pinmux, clock, and polling driver behavior.
- Provide a small hardware smoke test for each supported SoC family.

Samples may contain board-specific startup code, linker scripts, and minimal
runtime shims. These files are not public HAL APIs.

### RTOS Integration

Owned paths:

- `port/zephyr/`
- `zephyr/`
- `dts/`
- future NuttX integration paths

Rules:

- RTOS APIs belong in the integration layer, not in HAL core.
- RTOS driver callbacks should translate framework config into HAL config.
- Devicetree bindings and board metadata belong in integration paths.
- Keep driver policy decisions close to the RTOS driver entry point.

## Dependency Direction

Allowed dependencies:

- standalone sample -> HAL core
- Zephyr driver -> Zephyr platform glue -> HAL core
- future NuttX driver -> NuttX platform glue -> HAL core
- HAL core -> `openlisa_platform_*()` abstraction

Disallowed dependencies:

- HAL core -> Zephyr headers or APIs
- HAL core -> NuttX headers or APIs
- HAL core -> standalone sample files
- HAL core -> local machine paths or reference-tree names

## Image And Boot Artifacts

Boot image helpers are part of the integration or sample build flow:

- Zephyr owns its SoC boot header and post-build image patching.
- Standalone samples own their local boot header, startup, linker script, and
  image patch command.
- Shared host-side image patching helpers can live under `tools/` when they are
  useful outside one RTOS.

The boot image starts with a vector table, followed by a firmware header and
application code. The header patch tool writes image size and checksums after
the binary has been generated.

## Adding A Driver

1. Add or extend RTOS-neutral register definitions and helpers in HAL core.
2. Add host tests for parameter validation, register encoding, and edge cases.
3. Add or update standalone sample coverage when hardware bring-up benefits
   from direct testing.
4. Add the Zephyr wrapper, binding, and board wiring.
5. Add future NuttX wrapper code against the same HAL core API.
6. Update documentation and reusable command files.
