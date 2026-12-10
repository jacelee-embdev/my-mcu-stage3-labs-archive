**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 STOP 模式与 EXTI 按键唤醒实验

## 工程概述

本工程使用 PA8 上的按键控制 Cortex-M7（CM7）进入 D1 域 STOP 模式。第一次按键发出进入 STOP 的请求，下一次按键通过 EXTI8 唤醒 CM7。USART1 日志用于观察进入 STOP、唤醒和恢复运行三个阶段。Cortex-M4（CM4）通过 HSEM 0 与 CM7 同步启动，随后进入空循环。

## 进入 STOP 与唤醒流程

1. [GPIO 初始化](CM7/Core/Src/gpio.c)将 PA8 配置为内部下拉、上升沿中断。[`EXTI9_5_IRQHandler()`](CM7/Core/Src/stm32h7xx_it.c) 将 EXTI8 交给 HAL 处理。
2. [CM7 主程序](CM7/Core/Src/main.c)的 EXTI 回调以 120 ms 为间隔过滤重复触发。正常运行时，回调仅设置进入 STOP 的请求标志。主循环完成当前的 1000 ms 延时后检查标志，因此按下按键到进入 STOP 可能有约一秒的等待。
3. `Enter_Stop_Test()` 打印进入提示，暂停 HAL 时基并清除挂起事件，再以 `PWR_STOPENTRY_WFI` 请求 D1 域进入 STOP。实验运行中的这次低功耗请求作用于 D1 域。CM4 在双核启动同步后继续执行空循环。
4. 下一次 PA8 上升沿唤醒 CM7。唤醒时的 EXTI 回调不会再提交 STOP 请求。程序从 STOP 调用返回后恢复 HAL 时基，重新配置系统时钟和 USART1，并以唤醒时刻重新开始 120 ms 消抖。主循环随后恢复定时输出。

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
3. 确认按下 KEY 时 PA8 由低变高。打开串口终端并复位板卡，等待启动提示 `[LP] Press KEY to enter STOP.` 和约每秒一次的 `[CM7] System Running...`。
4. 按一次 KEY，等串口显示 `[LP] Enter STOP. Press KEY again to wake.`，此后预期周期日志暂停。松开按键后再按一次，产生新的上升沿。预期先看到 `[LP] Wakeup. System clock restored.`，然后周期日志恢复。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
