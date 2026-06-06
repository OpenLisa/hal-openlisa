# test-openlisa-zephyr

运行 OpenLISA HAL 的 Zephyr module 构建验证。该命令验证 Kconfig、CMake module 发现和 `openlisa_hal` 静态库编译。

## Command

```sh
west build -b native_sim zephyr/samples/hello_world -d <build-dir> --pristine=always -- -DEXTRA_CONF_FILE=<conf-file>
```

`<conf-file>` 至少包含：

```conf
CONFIG_OPENLISA_HAL=y
CONFIG_OPENLISA_HAL_ARCS=y
```

或：

```conf
CONFIG_OPENLISA_HAL=y
CONFIG_OPENLISA_HAL_VENUSA=y
```

## Expected Result

Zephyr build 通过，并生成 `modules/hal_openlisa/libopenlisa_hal.a`。

## UART Polling Wrapper

验证 Zephyr serial polling wrapper、devicetree binding，以及可选 `clock_cfg`
UART 分频配置路径：

```sh
west build -b native_sim modules/hal/openlisa/tests/zephyr/uart_polling -d <build-dir> --pristine=always
```

## Expected Result

Zephyr build 通过，OpenLISA UART wrapper 并入 Zephyr `drivers__serial`，同时生成 `modules/hal_openlisa/libopenlisa_hal.a`。

## Hello World Board Smoke

验证两个 SoC 的最小 Zephyr board、SoC、devicetree、serial console 与 HAL module
集成是否可构建：

```sh
west build -b listenai_arcs_evb zephyr/samples/hello_world -d <build-dir> --pristine=always
west build -b listenai_venusa_evb zephyr/samples/hello_world -d <build-dir> --pristine=always
```

## Expected Result

两个 board 的 `hello_world` 构建均通过，并生成 `zephyr/zephyr.elf`。

## Watchdog Smoke

验证 ARCS watchdog devicetree binding、Zephyr wrapper 和 HAL watchdog helper
是否可构建：

```sh
west build -b listenai_arcs_evb modules/hal/openlisa/tests/zephyr/watchdog_smoke -d <build-dir> --pristine=always
```

## Expected Result

构建通过，OpenLISA watchdog wrapper 并入 Zephyr `drivers__watchdog`，同时生成
`modules/hal_openlisa/libopenlisa_hal.a`。该 smoke 不启动 watchdog timeout。

## Timer/Watchdog Hardware Validation

在 ARCS 实板上验证 Zephyr system timer tick、watchdog feed 和 watchdog reset：

```sh
west build -b listenai_arcs_evb modules/hal/openlisa/tests/zephyr/timer_watchdog_hw -d <build-dir> --pristine=always
cskburn -s /dev/ttyACM0 -b 3000000 -C arcs 0x0 <build-dir>/zephyr/zephyr.bin
```

## Expected Result

UART 日志应包含多次 `TIMER HW PASS`、`WATCHDOG HW FEED PASS` 和
`WATCHDOG HW RESET ARMED`，随后再次出现 Zephyr boot banner。验证完成后应刷回
非 watchdog 镜像，避免开发板持续复位循环。
