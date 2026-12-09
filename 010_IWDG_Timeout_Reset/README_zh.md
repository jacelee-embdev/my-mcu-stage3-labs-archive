**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 独立看门狗超时复位实验

## 工程概述

本工程演示 STM32H757XIH6 的 Cortex-M7（CM7）如何使用独立看门狗 IWDG1。主循环先在超时前刷新计数器，再故意让计数器在延时中耗尽。USART1 的启动和运行日志用来观察程序执行到哪一步，以及超时后何时重启。

## 看门狗配置与运行顺序

Cortex-M4（CM4）通过硬件信号量 HSEM 0 与 CM7 同步启动，完成 HAL 初始化后进入空循环。CM7 唤醒 CM4 后初始化 GPIO、USART1 和 IWDG1。看门狗配置见 [iwdg.c](CM7/Core/Src/iwdg.c) 和 [CubeMX 工程](STM32H757XIH6.ioc)。

| 参数 | 配置 |
|---|---|
| 时钟 | 内部低速振荡器 LSI，标称 32 kHz |
| 预分频 | 64 |
| 重装载值 | 1500 |
| 窗口值 | 4095，关闭提前刷新限制 |

按 `T = (1500 + 1) × 64 / 32000` 估算，从刷新到超时约为 3.0 秒，实际时间随 LSI 频率变化。[CM7 主程序](CM7/Core/Src/main.c) 按以下顺序执行。

1. 初始化 IWDG1 后，输出 `Start`。
2. 输出 `[CM7] System Running1...`，调用 `HAL_IWDG_Refresh()`，延时 1000 ms。
3. 输出 `[CM7] System Running2...`，再次刷新，随后进入 4000 ms 延时。
4. 看门狗预计在这次延时期间超时并触发复位。重新启动后，串口再次输出 `Start`。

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

1. 确认板卡为 STM32H757XIH6 提供与 HSE 旁路配置匹配的 25 MHz 外部时钟，并启用两个核心的启动。使用 SWD 将两份固件烧录到各自的 Flash 区域。分开烧录时，避免第二次擦除第一份固件所在的区域。
2. 将板上的 USART1 TX（PA9）接到 3.3 V USB 转串口模块的 RX，并共地。PA10 为 USART1 RX，仅观察日志时可省去该引脚的连接。串口终端设为 `115200` 波特率、8 数据位、无校验、1 停止位、无硬件流控。
3. 打开串口终端，复位板卡并让固件连续运行。预期反复看到 `Start`、`[CM7] System Running1...` 和 `[CM7] System Running2...`。第二条运行日志约在第一条之后一秒出现。第二条运行日志到下一次 `Start` 的间隔约为看门狗超时加上启动时间。`[CM7] System Running3...` 位于 4000 ms 延时之后，正常的超时复位演示中不会出现。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
