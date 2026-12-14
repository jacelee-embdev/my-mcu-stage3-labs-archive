**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 与 CM4 共用 USART1 日志模板

## 工程用途

本工程是后续双核实验的基础模板。工程 002 只有 Cortex-M7（CM7）通过 USART1 打印日志，Cortex-M4（CM4）完成启动同步后进入空循环。本模板让两个核在各自的主循环中调用 `Debug_Printf()`，直接向同一个 USART1 发送日志。只需打开一个串口终端，就能根据行首的核名判断两个核是否都已进入主循环。

| 核心 | 默认输出 | 每次调用后的延时 |
|---|---|---|
| [CM7](CM7/Core/Src/main.c) | `[CM7] System Running...` | 1000 ms |
| [CM4](CM4/Core/Src/main.c) | `[CM4] System Running...` | 500 ms |

## 两个核如何共用串口

启动同步和日志发送分别使用两个硬件信号量。复用模板时，请为这两项功能保留各自的编号。

1. **HSEM 0 用于启动同步。** CM4 开启 HSEM 0 通知，进入 D2 域 STOP 模式。CM7 等待 CM4 进入该状态，初始化 HAL 和系统时钟，先占用 HSEM 1，再获取并释放 HSEM 0 唤醒 CM4。
2. **HSEM 1 保护串口初始化。** CM4 唤醒后初始化 HAL，通过 `__HAL_RCC_C2_USART1_CLK_ENABLE()` 使能本核的 USART1 时钟请求。只有 CM7 配置 GPIO 和 [USART1](CM7/Core/Src/usart.c)。CM7 完成 `MX_USART1_UART_Init()` 后才释放 HSEM 1，避免 CM4 在串口就绪前写入数据。
3. **HSEM 1 也保护每条日志。** 两个核分别编译同一份 [debug.c](Common/Debug/debug.c)。`Debug_Printf()` 取得 HSEM 1 后调用 `vprintf()`，由各核的 `_write()` 逐字节调用 `__io_putchar()` 写入 `USART1->TDR`。发送方刷新 `stdout`，等待发送完成标志 `TC` 后再释放信号量。这样，即使两核同时请求打印，正常发送时两条记录的字符也不会交错。

## 构建和烧录

将 GNU Make 和 Arm GNU Toolchain（`arm-none-eabi-gcc`、`arm-none-eabi-objcopy`、`arm-none-eabi-size`）加入 `PATH`。在本工程目录执行以下命令，构建两份固件。

```sh
make -C Makefile
```

| 核心 | 输出文件名（不含扩展名） | Flash 起始地址 |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

确认板卡启用了双核启动，通过 SWD 将两份固件写入各自的 Flash 区域。`.hex` 自带地址，使用 `.bin` 时按表格指定起始地址。分次烧录时，保留先写入的固件。

也可以在 VS Code 中打开工程目录。[构建任务](.vscode/tasks.json)支持 `Build All`、`Build CM4` 和 `Build CM7`。[Cortex-Debug 启动配置](.vscode/launch.json)先执行 `Build All`，再通过 J-Link 和 SWD 加载两个核的 `.elf`，停在 CM7 的 `main`。使用前将 `serverpath` 改为本机 J-Link GDB Server 路径，并确保 `arm-none-eabi-gdb` 可用。

## 观察串口输出

将 PA9（USART1 TX）接到 3.3 V USB 转串口模块的 RX，并共地。只看日志时可不接 PA10（USART1 RX）。终端设为 115200 波特率、8 数据位、无校验、1 停止位、无硬件流控。打开终端后复位板卡，调试时从 `main` 继续运行。

正常情况下，CM7 约每秒输出一行，CM4 约每秒输出两行。两核各自计时，首行来自哪个核、相邻几行如何排列都可能变化。检查时关注两种前缀是否持续出现，以及每行是否完整。

## 复用模板

复制整个工程，保留两核的启动同步代码、[CM7 Makefile](Makefile/CM7/Makefile) 和 [CM4 Makefile](Makefile/CM4/Makefile) 中的 `Common/Debug` 源文件及头文件路径。将主循环中的示例消息换成业务日志，例如在 CM4 中记录计数值。

```c
static unsigned long count = 0;
Debug_Printf("[CM4] count=%lu\r\n", count++);
HAL_Delay(500U);
```

- 每条日志用一次调用写完，自行加上核名和 `\r\n`。直接调用 `printf()` 会绕过互斥保护，分多次调用 `Debug_Printf()` 也会给另一个核留下插入日志的机会。
- 在 HAL 时基正常运行、中断未屏蔽的主循环中调用。等待 HSEM 1 的超时为 100 ms，每次等待串口标志的超时为 5 ms。成功时返回字符数，失败时返回 `-1`。发送中途超时可能只输出部分内容。
- 如需关闭两个核的日志，将 [debug.h](Common/Debug/debug.h) 中的 `DEBUG_LOG_ENABLE` 设为 `0U`，重新构建并烧录两份固件。此时 `Debug_Printf()` 返回 `0`。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
