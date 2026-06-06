# Commands

本目录记录 OpenLISA HAL 项目可复用命令规范。执行构建、测试、校验等固定流程前，应优先查看这里是否已有对应命令文档。

## 当前命令

- `validate-openlisa-layout.md`: 校验 OpenLISA HAL 基础目录和 RTOS-neutral include 边界。
- `test-openlisa-host.md`: 运行 OpenLISA host CTest。
- `test-openlisa-zephyr.md`: 运行 OpenLISA Zephyr module 构建验证。
- `build-openlisa-hello-world.md`: 构建不依赖 Zephyr 的 OpenLISA HAL hello_world 样例。
- `build-openlisa-gpio-sample.md`: 构建不依赖 Zephyr 的 OpenLISA HAL GPIO 外设样例。
- `bringup-openlisa-arcs.md`: ARCS Zephyr smoke 镜像构建、烧录、串口抓取和 J-Link cJTAG 调试流程。

## 项目文档

- `../../docs/architecture.md`: OpenLISA HAL、裸机样例、RTOS 集成层边界。
- `../../docs/development.md`: 开发流程、验证矩阵和提交前检查清单。
