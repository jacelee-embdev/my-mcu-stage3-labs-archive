**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 USART1 中断接收与环形缓冲区回显实验

## 实验目的

在 CM7 上使用 USART1 接收中断逐字节读取数据，由环形缓冲区暂存，再由主循环按写入顺序回显。实验展示中断与主循环如何共享缓冲区，以及缓冲区满时如何为新数据腾出空间。

## 双核启动与串口配置

[CM7 主程序](CM7/Core/Src/main.c) 使用内部 64 MHz HSI 驱动 PLL1，系统时钟为 480 MHz，HCLK 为 240 MHz。CM7 通过 HSEM 0 唤醒 CM4，随后初始化 GPIO、USART1 和环形缓冲区，并启动第一次单字节中断接收。CM4 完成启动同步后进入空循环。

| USART1 信号 | MCU 引脚 | USB 转串口模块 |
|---|---|---|
| TX | PA9 | RX |
| RX | PA10 | TX |
| GND | GND | GND |

[串口配置](CM7/Core/Src/usart.c) 为 **115200、8N1、无硬件流控**。使用 3.3 V 逻辑电平的串口模块。

## 中断接收与回显

1. `HAL_UART_Receive_IT()` 启动单字节接收。[USART1 中断处理函数](CM7/Core/Src/stm32h7xx_it.c) 交由 HAL 处理。接收成功后，`HAL_UART_RxCpltCallback()` 调用 `RingBuffer_PushByte()` 存入字节，并启动下一次接收。
2. [环形缓冲区](Middlewares_User/RING_BUFFER/ring_buffer.c) 的存储空间为 256 字节，保留一个槽位区分满和空，可暂存 255 字节。写满后，入队会丢弃最旧的字节，以保留新到的数据。
3. 主循环短暂屏蔽 USART1 中断后调用 `RingBuffer_PopByte()`，避免中断在覆盖旧数据时同时修改读索引。取出后恢复原中断状态，再调用阻塞式 `HAL_UART_Transmit()` 发回该字节。缓冲区为空时继续轮询。
4. UART 出错时，如果 HAL 已将 USART1 接收状态恢复为 READY，错误回调会重新启动单字节接收。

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

1. 确认板卡启用双核启动，通过 SWD 将两份固件烧录到各自的 Flash 起始地址。分开烧录时保留另一核心的镜像。
2. 按引脚表交叉连接 TX 和 RX 并共地。串口终端选择 115200、8N1、无流控，关闭本地回显。
3. 复位板卡后发送 `hello`，终端应收到相同的五个字节。每个字节收到就会入队，发送时可关闭自动追加换行。终端若附加了 CR 或 LF，程序也会原样回显这些字节。
4. 用多组短消息检查回显顺序。若发送数据仍无回显，检查 TX/RX、共地、两份镜像和 CM7 是否进入主循环。若接收速度持续高于出队速度，缓冲区可能覆盖旧字节，长时间连续传输可能有缺失。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
