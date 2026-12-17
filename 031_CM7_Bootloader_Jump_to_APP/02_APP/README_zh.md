**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 双核 APP 启动与 USART1 日志

本目录生成 CM7 和 CM4 的应用固件。复位时 CM4 直接从 Bank 2 启动，CM7 则先执行 [Bootloader](../01_Bootloader/README_zh.md)。两个核在应用阶段通过硬件信号量完成启动同步，随后共用 USART1 输出日志。三份固件的烧录方法见[实验说明](../README_zh.md)。

## 向量表与启动地址

| 核心 | 链接脚本 | Flash 起始地址 | 相对所在 Bank 的偏移 |
|---|---|---|---|
| CM7 | [896 KiB 应用区](Makefile/CM7/stm32h757xx_flash_CM7.ld) | `0x08020000` | `0x00020000` |
| CM4 | [1024 KiB 应用区](Makefile/CM4/stm32h757xx_flash_CM4.ld) | `0x08100000` | `0x00000000` |

[系统初始化代码](Common/Src/system_stm32h7xx_dualcore_boot_cm4_cm7.c)启用 `USER_VECT_TAB_ADDRESS`。CM7 的 `SystemInit()` 将 `SCB->VTOR` 指向 Bank 1 基址加 `0x20000`，与 Bootloader 跳转前设置的地址一致。重新生成工程后应核对这一偏移，避免中断使用 Bootloader 的向量表。

## 启动顺序

1. [CM4](CM4/Core/Src/main.c) 开启 HSEM 0 通知，让 D2 域进入 STOP 模式等待唤醒。
2. [CM7](CM7/Core/Src/main.c) 确认 D2 域进入停止状态，初始化 HAL 和系统时钟，先占用 HSEM 1，再获取并释放 HSEM 0 唤醒 CM4。等待 D2 域停止或恢复超时都会进入 `Error_Handler()`。
3. CM4 唤醒后初始化 HAL，并使能本核的 USART1 时钟请求。CM7 配置 GPIO 和 [USART1](CM7/Core/Src/usart.c)，在持有 HSEM 1 时用 `printf()` 输出 `[CM7] APP started.`，随后释放 HSEM 1。这样 CM4 在串口就绪后才能打印日志。

## 构建与验证

在本目录执行 `make -C Makefile`，或运行 [Build All](.vscode/tasks.json)。两份镜像分别位于 `Makefile/CM4/build/` 和 `Makefile/CM7/build/`。[调试配置](.vscode/launch.json)先构建并加载两份 APP，再停在 CM7 的 `main`。请核对 J-Link GDB Server 路径，并确保 Bank 1 起始处已有 Bootloader。

在 USART1（115200、8N1、无流控）上观察以下输出。两个核独立计时，日志排列顺序可能变化。

| 主循环输出 | 每次调用后的延时 |
|---|---:|
| `[CM7] System Running...` | 5000 ms |
| `[CM4] System Running...` | 10000 ms |

两核都调用 [Debug_Printf()](Common/Debug/debug.c)，取得 HSEM 1 后发送整条记录，等待发送完成再释放。等待信号量的超时为 100 ms，等待单个串口标志的超时为 5 ms。若需关闭 APP 日志，将 [debug.h](Common/Debug/debug.h) 中的 `DEBUG_LOG_ENABLE` 设为 `0U`，重新构建并烧录两份 APP。Bootloader 的提示仍会输出。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
