# ARCS IP Inventory

This inventory records known ARCS peripheral IP origins and the preferred
porting strategy. It is a planning aid for HAL and RTOS integration work, not a
source-code dependency list.

## IP Table

| Area | IP | Vendor | Notes | Porting Strategy |
| --- | --- | --- | --- | --- |
| CPU | N310 | Nuclei | RISC-V core. | Reuse Zephyr Nuclei/RISC-V support and keep SoC boot glue minimal. |
| UART | OpenLISA UART | LISTENAI | Custom register layout already used by console bring-up. | Keep the RTOS-neutral HAL wrapper and thin Zephyr/NuttX drivers. |
| GPIO | ATCGPIO100 | Andes | AndesTech GPIO controller. | Reuse the known ATCGPIO100 register model; keep OpenLISA-specific glue in this HAL. |
| I2C | ATCI2C200 | Andes | AndesTech I2C controller. | Check existing RTOS driver support first; add only the missing SoC glue or wrapper. |
| SPI | ATCSPI200 | Andes | AndesTech SPI controller. | Prefer existing ATCSPI200 driver logic; isolate clock, pinmux, DMA, and chip-select glue. |
| Flash controller | ATCSPI200 variant | Andes | Flash controller uses an ATCSPI200-derived block. | Share SPI register helpers where possible; keep flash policy in RTOS/storage integration. |
| QSPI LCD | ATCSPI200 variant | Andes | Display-facing QSPI variant. | Reuse SPI core helpers, then add display-specific command/data handling. |
| QSPI Sensor In | ATCSPI200 variant | Andes | Sensor input QSPI variant. | Reuse SPI core helpers, then add capture-specific wrapper logic. |
| SDIO | FTSDC021 | Faraday | Faraday SD/SDIO/MMC controller. | Prefer existing FTSDC021 knowledge in RTOS trees; keep board clocks, reset, and DMA glue local. |
| SD/SDIO/MMC | FTSDC021 | Faraday | Version string observed as `001.20131112`. | Treat SDIO and SD/MMC as one IP family unless register differences require a split. |
| USB | Mentor MUSB | Siemens EDA | Mentor MUSBMHDRC; TI is a major licensed user. | Reuse MUSB controller support where available; keep PHY, clocks, and board mode selection separate. |
| System timer | Nuclei timer | Nuclei | 32-bit counter and compare path used by the Zephyr kernel clock. | Keep the HAL helper minimal and let Zephyr own tick accounting and interrupt policy. |
| Watchdog | ATCWDT200-style watchdog | Andes | Magic write-enable and restart keys with staged interrupt/reset timing. | Keep register configuration and feed helpers in HAL; keep timeout policy in RTOS wrappers. |
| BLE | RivieraWaves BLE | CEVA / RivieraWaves | BLE controller stack-facing block. | Keep out of the baseline HAL until transport, firmware, and controller ownership are defined. |
| BT Classic | RivieraWaves BT | CEVA / RivieraWaves | Classic Bluetooth block. | Keep optional; avoid mixing wireless stack policy into HAL core. |
| WiFi MAC | RivieraWaves WiFi | CEVA / RivieraWaves | WiFi MAC block. | Keep optional; model firmware loading and host interface outside HAL core. |
| Dual Timer | ARM SP804 | Arm | LOAD, VALUE, CONTROL, INTCLR, RIS, MIS, and BGLOAD layout matches SP804. | Prefer an SP804-style timer driver or wrapper; HAL should only cover SoC integration gaps. |

## Reuse Rules

- Prefer proven RTOS drivers for standardized IP blocks before writing a new
  OpenLISA-specific driver.
- Keep reusable register helpers in HAL only when they are needed by both
  Zephyr and future NuttX integration.
- Keep RTOS device models, devicetree bindings, Kconfig, DMA channel policy,
  callback lists, and locking in RTOS integration layers.
- Do not add wireless stack, filesystem, USB class, or storage policy to HAL
  core.
