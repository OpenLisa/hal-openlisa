# bringup-openlisa-arcs

ARCS board bring-up recipe for OpenLISA HAL and Zephyr integration. Use this
when building a Zephyr smoke image, flashing it with `cskburn`, capturing UART
logs, or attaching J-Link over cJTAG.

## Build

Use the workspace `west` command. If `west` is not in `PATH`, prefer the
project virtual environment entry.

```sh
west build -b listenai_arcs_evb modules/hal/openlisa/tests/zephyr/gpio_loopback -d build/openlisa_arcs_gpio_loopback
```

Expected result:

- Build succeeds.
- `build/openlisa_arcs_gpio_loopback/zephyr/zephyr.bin` is generated.
- The post-build image patch step prints an ARCS image header summary.

## Burn

Flash the generated image at offset `0x0`. ARCS EVB usually appears as
`/dev/ttyACM0`; verify the active port before burning when multiple boards are
attached.

```sh
cskburn -s /dev/ttyACM0 -b 3000000 -C arcs 0x0 build/openlisa_arcs_gpio_loopback/zephyr/zephyr.bin
```

Expected result:

- `cskburn` enters update mode, erases the target range, burns the image, and
  resets the board.
- Do not open a serial monitor on the same device while burning.

## UART Capture

OpenLISA Zephyr bring-up uses `115200` baud unless a board or test explicitly
documents another rate.

```sh
python3 - <<'PY'
import time, serial

ser = serial.Serial()
ser.port = "/dev/ttyACM0"
ser.baudrate = 115200
ser.timeout = 0.1
ser.dtr = False
ser.rts = False
ser.open()
ser.setDTR(False)
ser.setRTS(False)

end = time.time() + 12
buf = bytearray()
while time.time() < end:
    chunk = ser.read(1024)
    if chunk:
        buf.extend(chunk)

ser.close()
text = buf.decode("utf-8", "replace")
print(text)
print("boots", text.count("*** Booting Zephyr"))
print("pass", text.count("GPIO LOOPBACK PASS"))
print("poll_pass", text.count("GPIO LOOPBACK POLL PASS"))
print("fail", text.count("GPIO LOOPBACK FAIL"))
print("fault", text.count("fault") + text.count("Fault"))
PY
```

Expected GPIO loopback result with PA4 connected to PA5:

- One Zephyr boot banner.
- Three polling pass lines.
- Interrupt pass lines with a monotonically increasing `irq_count`.
- No `GPIO LOOPBACK FAIL` and no fault dump.

## J-Link cJTAG

For OpenLISA Zephyr ARCS images, debug HART 0 / AP with the core0 scan script.
Use the core1 / CP script only when intentionally debugging CP firmware.

Start a GDB server:

```sh
JLinkGDBServerCLExe \
  -device ARCS \
  -if cJTAG \
  -speed 4000 \
  -select USB=<jlink-serial> \
  -jlinkscriptfile <jtagscan0.JLinkScript> \
  -JLinkDevicesXMLPath <JLinkDevices.xml> \
  -port 2331 \
  -swoport 2332 \
  -telnetport 2333
```

Attach with the Zephyr SDK GDB:

```sh
riscv64-zephyr-elf-gdb build/openlisa_arcs_gpio_loopback/zephyr/zephyr.elf
(gdb) target remote :2331
(gdb) monitor halt
```

Quick non-GDB probe:

```sh
printf 'Connect\n\n\nHalt\nRegs\nExit\n' | \
  JLinkExe -NoGui 1 -Device ARCS -If cJTAG -Speed 4000 \
    -JLinkScriptFile <jtagscan0.JLinkScript>
```

The blank lines after `Connect` answer J-Link's chain prompt. Without them,
`Halt` and `Regs` can be consumed as prompt input.

## Debug Notes

- ARCS Zephyr direct-app bring-up uses HART 0 / AP.
- If timer or GPIO interrupts fault shortly after boot, check that Zephyr sets
  the Nuclei ECLIC non-vector entry through `mtvt2` and that the image was
  rebuilt after Kconfig changes.
- If serial output is absent, first ensure no process owns the UART device,
  then burn again and capture immediately after `cskburn` resets the board.
