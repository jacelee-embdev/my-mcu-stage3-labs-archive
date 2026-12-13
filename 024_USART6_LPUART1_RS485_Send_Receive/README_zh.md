**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 USART6 与 LPUART1 的 RS-485 收发实验

## 实验目的

在 STM32H757XIH6 的 Cortex-M7（CM7）上，通过 USART6 和 LPUART1 驱动外接 RS-485 收发模块，用 GPIO 控制收发方向。先观察 USART6 周期发送的测试字节，接入两个 MAX485 模块后，再让两路串口轮流发送并校验对方收到的字节，理解 RS-485 半双工通信的方向切换和数据校验。

## 工作原理

[CM7 入口](CM7/Core/Src/main.c) 完成双核启动同步后，初始化 USART1、USART6 和 LPUART1，再调用 `RS485_Init()`。Cortex-M4（CM4）通过 HSEM 0 参与启动同步，完成 HAL 初始化后进入空循环。

[RS-485 驱动](BSP/RS485/rs485.c) 将两路串口的方向引脚初始化为低电平。发送时先拉高方向引脚，用阻塞式 HAL 调用发送。发送成功时，HAL 等待最后一位发出。调用返回后，驱动将方向引脚拉低，释放总线并恢复接收。接收函数保持低电平，按超时设置尝试读取一个字节。

## 硬件连接

方向引脚按 [rs485_config.h](BSP/RS485/rs485_config.h) 配置。将串口 TX 接模块 DI，RX 接模块 RO，方向 GPIO 同时接 DE 和低有效的 `/RE`（有的模块标作 `RE`）。按模块规格供电并共地。选用与 MCU 引脚电平兼容的模块或电平转换方案。

| 通道 | TX → DI | RX ← RO | GPIO → DE 和低有效 RE |
|---|---|---|---|
| USART6 | PG14 | PG9 | PG12 |
| LPUART1 | PB6 | PB7 | PD4 |

RS-485 两路串口均为 `115200 8N1`，关闭硬件流控。查看日志时，将 PA9（USART1 TX）接到 3.3 V USB 转串口模块的 RX 并共地。日志终端也设为 `115200 8N1`。

## 构建与烧录

将 GNU Make 和 Arm GNU Toolchain 加入 `PATH`。在实验目录中运行以下命令，也可以在 VS Code 中选用 [Build All](.vscode/tasks.json) 任务。

```sh
make -C Makefile
```

| 核心 | 输出文件名（不含扩展名） | Flash 起始地址 |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

构建会生成 `.elf`、`.hex` 和 `.bin`。启用双核启动并通过 SWD 烧录两份镜像。分开烧录时保留已写入的 Flash 区域。单独修改测试模式后，只需运行 `make -C Makefile/CM7` 并重新烧录 CM7。[CM7 Makefile](Makefile/CM7/Makefile) 编译 RS-485 驱动。保留的 `rs485_uart_adapter.c` 用于接入其他工程的 `uart_device.h`，当前实验无需该适配层。

## 默认模式 · 单模块发送

1. 在 USART6 接一个模块。用 USB 转 RS-485 适配器接入总线并以十六进制方式查看接收数据。
2. 复位后，CM7 每轮发送一个 `0x55`，发送后延时 10 ms，并在下一轮重复。接收端应持续显示 `55`。也可观察 PG12，确认它在发送时拉高，结束后回到低电平。
3. 发送错误时 USART1 会输出 `USART6 FAIL: TX error`。成功发送时 USART1 没有逐字节日志，验证结果以 RS-485 接收端看到的数据为准。

## 两个 MAX485 模块到位后 · 双向校验

分别给 USART6 和 LPUART1 接一个模块，再按模块标识连接总线的 A、B 和参考地。打开 [CM7 的 main.c](CM7/Core/Src/main.c)，将 `Two-module bidirectional test` 所在行的 `#if 0` 改为 `#if 1`，并将 `Single-module transmit test` 的 `#if 1` 改为 `#if 0`，使两个 `RS485Test_Run()` 实现中只有一个参与编译。

重新构建并烧录 CM7 后，程序先由 USART6 发 `0x55`、LPUART1 接收，再由 LPUART1 发 `0xAA`、USART6 接收。每次收发调用设为 20 ms 超时，每轮结束后延时约 1 秒。串口终端应显示以下校验结果。

```text
USART6 -> LPUART1 PASS: expected 0x55, received 0x55
LPUART1 -> USART6 PASS: expected 0xAA, received 0xAA
```

若出现 `RX timeout or error` 或字节不匹配，先核对两端串口参数、模块 DI/RO 和 DE/RE 接线，再核对总线 A/B 标识和共地。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
