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
