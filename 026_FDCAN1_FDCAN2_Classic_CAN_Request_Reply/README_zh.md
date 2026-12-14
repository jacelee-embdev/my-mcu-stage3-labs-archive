**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 FDCAN1 与 FDCAN2 经典 CAN 请求应答实验

## 实验目标

本工程用同一颗 STM32H757XIH6 的两个核模拟两个 CAN 节点。Cortex-M7（CM7）通过 FDCAN1 每秒发送一次带序号的请求。Cortex-M4（CM4）通过 FDCAN2 接收并校验请求，再用另一个标识符原样回传 8 字节数据。CM7 将应答与当前请求逐项比对，匹配后通过 USART1 打印 `PASS`。

两个控制器都运行在正常模式，使用 **500 kbit/s 经典 CAN 标准数据帧**。报文经过外部总线。即使两个核在同一颗芯片上，也需要将两路 CAN 收发器接到同一条总线上。

## 硬件连接与时钟

| 核心与外设 | MCU 发送引脚 | MCU 接收引脚 | 用途 |
|---|---|---|---|
| [CM7 / FDCAN1](CM7/Core/Src/fdcan.c) | PB9 | PB8 | 发送请求，接收应答 |
| [CM4 / FDCAN2](CM4/Core/Src/fdcan.c) | PB6 | PB5 | 接收请求，发送应答 |
| [CM7 初始化的 USART1](CM7/Core/Src/usart.c) | PA9 | PA10 | 输出两个核的日志 |

1. 若开发板已配备两路 CAN 收发器，直接使用对应的总线端子。外接收发器时，将每路 MCU 的 TX 接到对应收发器的 TXD，RX 接到 RXD。不要将 MCU 引脚直接接到 CANH 或 CANL。
2. 两路收发器的 CANH 互连、CANL 互连，确认收发器处于正常工作模式。使用非隔离模块时共地。检查总线两端的终端电阻，若板上已有终端电阻，避免重复接入。
3. 将 PA9 接到 3.3 V USB 转串口模块的 RX 并共地。只看日志时可不接 PA10。终端设为 `115200 8N1`，关闭硬件流控。

[CM7 时钟配置](CM7/Core/Src/main.c)启用 HSE 旁路模式。[CubeMX 工程](STM32H757XIH6.ioc)为两路 FDCAN 选择 25 MHz 外部时钟。请确认板卡能提供该时钟。两路的预分频值均为 2，时间段 1 和 2 分别为 19 和 5 个时间量子，标称速率为 `25 MHz ÷ 2 ÷ (1 + 19 + 5) = 500 kbit/s`。

## 一次请求与应答

[报文定义](Common/CAN/can_link.h)把 8 字节载荷分为两个小端序的 32 位无符号整数，前四字节为序号，后四字节为序号按位取反的结果。第一轮序号为 1，请求和应答的载荷均为 `01 00 00 00 FE FF FF FF`。

| 方向 | 标准 ID | 接收方的处理 |
|---|---|---|
| CM7 → CM4 | `0x101` | [CM4](CM4/BSP/bsp_can.c) 检查第二个整数是否为第一个整数的按位取反值，校验通过才回传。 |
| CM4 → CM7 | `0x102` | [CM7](CM7/BSP/bsp_can.c) 检查是否仍在等待应答，并比对当前请求的序号和取反值。 |

两核各自编译[公共 CAN 驱动](Common/CAN/can_link.c)。各控制器只将指定的标准 ID 送入接收 FIFO0。IT0 中断回调记录新消息和丢帧标志，主循环负责读取、校验、发送和打印日志。两个核沿用工程 025 的[串口日志模块](Common/Debug/debug.c)，通过 HSEM 1 互斥输出。

## 构建与烧录

将 GNU Make 和 Arm GNU Toolchain 加入 `PATH`，在本工程目录执行以下命令。

```sh
make -C Makefile
```

| 核心 | 输出文件名（不含扩展名） | Flash 起始地址 |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

启用双核启动，将两份固件烧录到各自的 Flash 区域。`.hex` 自带地址，烧录 `.bin` 时按表格指定起始地址。使用 VS Code 时，[调试配置](.vscode/launch.json)会先执行 [Build All](.vscode/tasks.json)，再通过 J-Link 和 SWD 加载两个 `.elf`。根据本机安装位置调整 `serverpath`，调试器停在 CM7 的 `main` 后继续运行。

## 如何判断通信成功

打开串口终端并复位板卡。以下为按源码整理的预期输出，两核日志的先后顺序可能变化。

```text
[CM7] FDCAN1 ready, request every 1000 ms
[CM4] FDCAN2 ready, waiting for requests
[CM7] TX 0x101 seq=1 queued
[CM4] RX 0x101 seq=1 -> TX 0x102 queued
[CM7] RX 0x102 seq=1 PASS
```

`queued` 只表示报文已进入发送队列。观察 CM7 是否持续打印 `PASS`，且序号逐次递增，即可判断往返通信是否正常。

- `TX timeout` 表示报文在发送队列中挂起达 500 ms，驱动尝试取消发送。检查收发器、接线、终端电阻和两端速率。
- `Reply timeout` 表示 CM7 在本轮 500 ms 应答窗口内没有确认匹配的应答。先查找相同序号的 CM4 日志，确认请求是否到达、应答是否入队。
- `Unexpected reply` 表示 CM7 当前没有等待应答，或应答内容与当前请求不符。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
