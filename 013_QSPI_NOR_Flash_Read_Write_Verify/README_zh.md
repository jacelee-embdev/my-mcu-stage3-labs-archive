**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 QSPI NOR Flash 读写校验实验

## 工程概述

本工程在 Cortex-M7（CM7）上通过 QUADSPI 访问外部 NOR Flash。固件启动后识别器件，向 32 MiB 地址空间末端附近写入测试字符串，从同一地址读回，并通过 USART1 报告逐字节比较结果。Cortex-M4（CM4）通过 HSEM 0 与 CM7 同步启动，完成 HAL 初始化后进入空循环。

## 启动自检与驱动实现

[CM7 主程序](CM7/Core/Src/main.c)初始化 GPIO、USART1 和 QUADSPI，然后运行一次自检。

1. 调用 `norflash_init()` 读取 JEDEC ID、启用四线数据传输，并根据器件类型配置寻址。串口会输出读取到的 ID、识别类型和地址位宽。初始化失败时，程序报告错误并进入 `Error_Handler()`。
2. 调用 `norflash_write()`，从外部 Flash 偏移 `0x01FFFF38` 写入 `STM32H7 QSPI FLASH TEST`，共 24 字节，含字符串结束符。该地址距 32 MiB 空间末端 200 字节，实验需要支持四字节寻址的兼容 256 Mbit 器件。
3. 调用 `norflash_read()` 读回同样数量的字节，输出读回字符串，并用 `memcmp()` 比较全部 24 字节。校验结束后，主循环约每秒输出一条运行日志。

[NOR Flash 驱动](BSP/NORFLASH/Src/norflash.c)使用 256 字节页编程。写入前，驱动将目标所在的 4 KiB 扇区读入缓存，再检查目标字节。若任一目标字节不是 `0xFF`，驱动会擦除扇区，将新数据合入缓存并写回整扇区。自检每次启动都会写入测试区，并可能擦写从 `0x01FFF000` 开始的最后一个扇区。运行自检前，应确保该区域可用于测试。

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
3. 确认外部 NOR Flash 接到 [QUADSPI Bank 1](CM7/Core/Src/quadspi.c)。时钟为 PF10（CLK），片选为 PG6（NCS），IO0 至 IO3 依次为 PF8、PF9、PF7 和 PF6。
4. 打开串口终端并复位板卡。识别信息因器件而异。写入和读回成功时，预期看到以下校验日志，随后约每秒收到一条 `[CM7] System Running...`。固件在写操作返回后即打印 `Write done.`，以 `Verify OK: read matches write.` 判断自检是否通过。

```text
Write addr: 0x01FFFF38, len: 24
Write data: STM32H7 QSPI FLASH TEST
Write done.
Read addr: 0x01FFFF38, len: 24
Read data:  STM32H7 QSPI FLASH TEST
Verify OK: read matches write.
```

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
