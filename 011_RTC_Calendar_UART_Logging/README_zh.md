**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 RTC 日历与串口输出实验

## 工程概述

本工程在 Cortex-M7（CM7）上初始化 RTC 日历，读取年月日、时分秒和星期，并通过 USART1 输出。主循环在每次输出后调用 `HAL_Delay(3000)`。Cortex-M4（CM4）通过 HSEM 0 与 CM7 同步启动，完成 HAL 初始化后进入空循环。

## RTC 配置与读取流程

[RTC 初始化代码](CM7/Core/Src/rtc.c)采用 24 小时制，选择内部低速振荡器 LSI 作为 RTC 时钟源，异步和同步预分频寄存器分别设为 127 和 255。总分频系数为 `(127 + 1) × (255 + 1) = 32768`。工程的 LSI 标称频率为 32 kHz，按该频率估算，RTC 每累计一秒约需 1.024 秒实际时间，实板上还会受到 LSI 频率偏差的影响。USART1 日志的输出间隔由 HAL 延时和处理时间决定。

1. CM7 在双核启动同步后初始化 GPIO、USART1 和 RTC。`MX_RTC_Init()` 每次启动都写入 `2026-12-09 22:00:00`，并独立写入星期字段 `RTC_WEEKDAY_SATURDAY`（6），所以复位后会从这组预设值重新开始计时。
2. [CM7 主程序](CM7/Core/Src/main.c)先调用 `HAL_RTC_GetTime()`，再调用 `HAL_RTC_GetDate()`，两次读取都使用 `RTC_FORMAT_BCD`。读取时间会锁定日历影子寄存器，随后读取日期会解除锁定，使这一组日期和时间来自同一次读取。
3. `RTC_ReadDateTime()` 用 `BCD2BIN` 转换各字段，例如 `0x26` 转为 26。主循环先打印运行提示，再打印 `YYYY-MM-DD HH:MM:SS Weekday=n`，随后等待 3000 ms。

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
3. 打开终端并复位板卡。每组输出先显示 `[CM7] System Running...`，再显示 RTC 日历。第一条日历记录预计接近 `2026-12-09 22:00:00 Weekday=6`，后续约每隔 3 秒输出一组。星期值直接来自 RTC 中单独设置的字段，示例中的 6 代表周六，而 2026 年 12 月 9 日是周三。再次复位后，可观察日历是否回到预设时间。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
