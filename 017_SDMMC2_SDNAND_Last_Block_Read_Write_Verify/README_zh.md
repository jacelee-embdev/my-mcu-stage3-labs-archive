**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 SDMMC2 接口 SD NAND 末块读写校验实验

## 实验目的

CM7 通过 SDMMC2 读取 SD NAND 的容量和第 0 块的前 16 个字节，再对最后一个逻辑块执行一次 512 字节的写入与回读校验。通过 USART1 日志可以分别判断测试数据是否一致、原始数据是否写回。实验直接访问逻辑块，无需挂载文件系统。

> **每次启动都会在初始化成功后尝试覆盖末块。** 请使用允许丢失数据的测试介质。备份仅保存在 RAM 中，写入或回读出错会提前返回，复位或断电也可能导致原始数据丢失。

## 接口与启动

[CM7 主程序](CM7/Core/Src/main.c) 使用内部 64 MHz HSI 和 PLL1 将系统时钟配置为 480 MHz，通过 HSEM 0 唤醒 CM4。CM4 完成启动同步后进入空循环。CM7 初始化 GPIO 和 USART1，随后调用 `SDNAND_Init()`。请按 [SDMMC2 配置](CM7/Core/Src/sdmmc.c) 核对四位总线接线。

| 信号 | CK | CMD | D0 | D1 | D2 | D3 |
|---|---|---|---|---|---|---|
| 引脚 | PD6 | PA0 | PB14 | PB15 | PB3 | PB4 |

## 读写校验流程

初始化成功后，CM7 调用一次 [`SDNAND_Test()`](BSP/SDNAND/sdnand.c)。

1. 打印逻辑块数、块大小和容量。容量按总字节数右移 20 位计算，日志中的 `MB` 实际表示 MiB。读取第 0 块，以十六进制打印前 16 字节。
2. 确认逻辑块数至少为 2，选取 `LogBlockNbr - 1` 作为测试地址。先读取并备份该块，备份失败则跳过写入。
3. 按 `(i * 37U + 0x5AU) & 0xFFU` 生成 512 字节测试数据，写入后读回同一块。每次阻塞传输完成后，驱动等待卡回到 `HAL_SD_CARD_TRANSFER` 状态。传输与等待各自使用 1000 ms 超时。
4. 用 `memcmp()` 比较全部 512 字节。只要完成比较，无论结果是否一致，程序都会尝试写回备份。写回后没有再次回读校验。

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

1. 确认板卡已启用两个核心的启动。使用 SWD 将两份固件烧录到各自的 Flash 区域。分开烧录时，避免第二次擦除第一份固件所在的区域。
2. 将板上的 USART1 TX（PA9）接到 3.3 V USB 转串口模块的 RX，并共地。PA10 为 USART1 RX，仅观察日志时可省去该引脚的连接。串口终端设为 `115200` 波特率、8 数据位、无校验、1 停止位、无硬件流控。
3. 打开终端后复位板卡。正常情况下，容量和第 0 块摘要之后会出现以下日志。核对 `test sector` 的值是否比 `LogBlockNbr` 小 1。

```text
SD NAND verify: write/read PASS
SD NAND verify: restore done
[CM7] System Running...
```

`write/read FAIL` 表示回读内容与测试数据不同。即使出现 `PASS`，仍需单独检查是否有 `restore failed`。主循环约每秒打印一次 `System Running...`，部分错误返回后也会进入该循环。

若日志停在 `[CM7] SD NAND init start`，可检查 SDMMC2 接线及 `HAL_SD_Init()` 的返回值。该调用失败时会进入 `Error_Handler()`，此时主程序无法继续打印 `init failed`。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
