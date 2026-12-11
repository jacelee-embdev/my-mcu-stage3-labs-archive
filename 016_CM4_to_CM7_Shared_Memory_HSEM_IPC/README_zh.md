**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM4 到 CM7 的共享内存与 HSEM 通信实验

## 工程概述

Cortex-M4（CM4）约每秒向共享内存写入一条消息，释放硬件信号量通知 Cortex-M7（CM7）。CM7 检查消息标识，通过 USART1 输出序号和载荷。两个核心使用同一个 12 字节的消息区，起始地址为 `0x38001000`。

## 双核启动与消息传递

1. **启动同步。** CM4 使能 HSEM 0 的释放通知并进入 D2 域 STOP。CM7 完成系统时钟配置，获取并释放 HSEM 0 以唤醒 CM4，随后初始化 GPIO 和 USART1，开启 HSEM 1 的释放通知及 `HSEM1_IRQn` 中断。
2. **发送。** [CM4 主循环](CM4/Core/Src/main.c)调用 `HAL_HSEM_FastTake(1)`。成功后递增发送序号，依次写入下表中的字段，执行内存屏障 `__DMB()`，再释放 HSEM 1。若未获取信号量，本轮跳过写入。每轮结束时延时 1000 ms。
3. **接收。** [中断服务函数](CM7/Core/Src/stm32h7xx_it.c)调用 `HAL_HSEM_IRQHandler()`。释放回调重新使能通知并置位接收标志。[CM7 主循环](CM7/Core/Src/main.c)清除标志，执行 `__DMB()`，将三个字段复制到局部变量并检查消息标识。

| 字段 | 类型 | 内容 |
|---|---|---|
| `magic` | `uint32_t` | 固定标识 `0x434D344D` |
| `sequence` | `uint32_t` | 第一次成功发送时为 1，随后逐条递增 |
| `payload` | `uint32_t` | `1000 + sequence` |

共享区只保存最新一条消息。CM7 读取时没有获取信号量，也没有逐条确认机制。若 CM7 在调试中暂停，CM4 可能覆盖尚未读取的数据，恢复后可观察到序号跳变。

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

在 VS Code 中打开本实验目录，可以运行 `Build All`、`Build CM4` 或 `Build CM7` 任务。随工程提供的 Cortex-Debug 启动配置使用 J-Link 和 SWD 调试 CM7。启动配置会先执行 `Build All`，再加载 CM4 和 CM7 两份 ELF。请将 [`launch.json`](.vscode/launch.json) 中的 `serverpath` 改为本机 J-Link GDB Server 的安装路径，确保 `arm-none-eabi-gdb` 可用。

## 烧录与观察

1. 确认板卡为 STM32H757XIH6 提供与 HSE 旁路配置匹配的 25 MHz 外部时钟，并启用两个核心的启动。使用 SWD 将两份固件烧录到各自的 Flash 区域。分开烧录时，避免第二次擦除第一份固件所在的区域。
2. 将板上的 USART1 TX（PA9）接到 3.3 V USB 转串口模块的 RX，并共地。PA10 为 USART1 RX，仅观察日志时可省去该引脚的连接。串口终端设为 `115200` 波特率、8 数据位、无校验、1 停止位、无硬件流控。
3. 打开串口终端，复位板卡。如果调试器停在 CM7 的 `main`，请继续运行。以下示例从序号 2 开始，第一条可见消息取决于两个核心的启动时序。

```text
CM7 ready, waiting CM4 message
CM7 recv <- CM4: seq=2 payload=1002
CM7 recv <- CM4: seq=3 payload=1003
```

确认后续消息约每秒出现一次，且载荷比序号大 1000。若出现 `CM7 recv invalid magic`，请核对两核使用的共享地址、字段布局和标识值。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
