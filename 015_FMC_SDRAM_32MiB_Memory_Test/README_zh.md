**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 FMC SDRAM 32 MiB 内存测试实验

## 工程概述

本工程在 Cortex-M7（CM7）上初始化 FMC Bank 2 的外部 SDRAM，并对从 `0xD0000000` 开始的 32 MiB 空间执行读写测试。测试依次检查数据线、地址混叠和全范围数据，并通过 USART1 报告结果。Cortex-M4（CM4）通过 HSEM 0 与 CM7 同步启动，随后进入空循环。

## FMC 初始化与内存测试

[CM7 主程序](CM7/Core/Src/main.c)通过 MPU 将 `0xD0000000–0xD1FFFFFF` 配置为可读写、不可缓存的区域。虽然 CM7 启用了 I-Cache 和 D-Cache，测试区仍按不可缓存属性访问。测试代码用 `volatile uint32_t` 指针逐字读写。

[FMC 配置](CM7/Core/Src/fmc.c)使用 32 位数据总线、12 位行地址、9 位列地址和 4 个内部 Bank，CAS 延迟为 2。FMC 选用 240 MHz 的 D1HCLK，SDRAM 时钟采用三分频，标称为 80 MHz。[SDRAM 初始化](BSP/SDRAM/sdram.c)依次使能时钟、等待 1 ms、预充电全部 Bank、发出八次自动刷新并加载模式寄存器，最后将刷新计数设为 1230。

启动时，`SDRAM_Test()` 执行三项检查。

1. **数据线。** 在基地址依次写入每个单位置一模式及其反码，每次立即读回比对。
2. **地址线。** 在基地址及偏移量为 2 的幂的字地址写入同一模式，逐个改写为反码并检查其他探测点，以检测不同地址是否指向同一位置。
3. **全范围。** 以 `0xA5A5A5A5` 和其反码分别作为种子，与字索引异或生成数据。每一轮先写满 32 MiB，再逐字读回比对。

测试会覆盖整个 SDRAM 区域。发现首个不匹配时，测试输出阶段、地址、预期值和读回值后返回。全部通过时输出 `SDRAM test PASS (32 MiB)`。测试返回后，程序进入主循环，约每秒打印一次运行日志。

## 构建固件

将 GNU Make 和 Arm GNU Toolchain（`arm-none-eabi-gcc`、`arm-none-eabi-objcopy`、`arm-none-eabi-size`）加入 `PATH`。在本实验目录运行以下命令，构建 CM4 和 CM7 两份固件。

```sh
make -C Makefile
```

需要单独构建某个核心时，运行 `make -C Makefile/CM4` 或 `make -C Makefile/CM7`。各核心的 `build/` 目录位于相应 Makefile 旁，产出同名的 `.elf`、`.hex` 和 `.bin` 文件。`.elf` 可用于调试，`.hex` 包含烧录地址，使用 `.bin` 则需在烧录工具中指定对应的起始地址。

| 核心 | 输出文件名（不含扩展名） | Flash 起始地址 |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

在 VS Code 中打开本实验目录，可以运行 `Build All`、`Build CM4` 或 `Build CM7` 任务。随工程提供的 Cortex-Debug 启动配置使用 J-Link 和 SWD 调试 CM7。使用前请先构建固件，并将 [`launch.json`](.vscode/launch.json) 中的 `serverpath` 改为本机 J-Link GDB Server 的安装路径，确保 `arm-none-eabi-gdb` 可用。

## 烧录与观察

1. 确认板卡启用了两个核心的启动，再使用 SWD 将两份固件烧录到各自的 Flash 区域。分开烧录时，避免第二次擦除第一份固件所在的区域。
2. 将板上的 USART1 TX（PA9）接到 3.3 V USB 转串口模块的 RX，并共地。PA10 为 USART1 RX，仅观察日志时可省去该引脚的连接。串口终端设为 `115200` 波特率、8 数据位、无校验、1 停止位、无硬件流控。
3. 确认板卡上的 SDRAM 连接与 FMC Bank 2 的 32 位配置匹配。固件使用内部 HSI 和 PLL 生成系统时钟。打开串口终端并复位板卡，预期先看到 `SDRAM TEST`。待全范围检查结束后，根据测试结果行判断是否通过。

```text
SDRAM TEST
SDRAM test PASS (32 MiB)
[CM7] System Running...
```

若看到 `SDRAM test FAIL`，可根据日志中的阶段和地址定位首个不匹配。周期运行日志仅表明测试已返回并进入主循环。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
