**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 I2C4 BL24C16F EEPROM 读写实验

## 工程概述

本工程在 Cortex-M7（CM7）上通过 I2C4 访问 BL24C16F EEPROM。每次启动时，固件向地址 `0x0000` 写入四个测试字节，再读回并比对，通过 USART1 报告结果。Cortex-M4（CM4）通过 HSEM 0 与 CM7 同步启动，完成 HAL 初始化后进入空循环。

## 启动自检与驱动实现

[CM7 主程序](CM7/Core/Src/main.c)初始化 GPIO、USART1 和 I2C4，再把 `hi2c4` 绑定到 EEPROM 驱动句柄。自检按以下顺序执行。

1. 调用 `BL24C16F_IsReady()` 检查 EEPROM 是否应答。
2. 从 `0x0000` 开始写入 `11 22 33 44`（十六进制），等待 EEPROM 完成内部写入。
3. 从同一地址读回四个字节，用 `memcmp()` 比较读写缓冲区。串口会报告器件未就绪、写入失败、读取失败、数据不匹配或读写成功。
4. 自检结束后进入主循环，约每秒输出一条运行日志。每次复位会再次写入 `0x0000–0x0003`，因此实验会覆盖这四个地址原有的数据。

[BL24C16F 驱动](BSP/BL24C16F/Src/bl24c16.c)将 2048 字节空间划分为 8 个 256 字节块。存储地址的高 3 位选择块，对应 7 位 I2C 地址 `0x50–0x57`。低 8 位作为块内地址传给 HAL。例如，`0x0156` 对应 HAL 设备地址 `0xA2` 和块内地址 `0x56`，其中 `0xA2` 是左移一位的 7 位地址 `0x51`。

驱动使用阻塞式 `HAL_I2C_Mem_Read()` 和 `HAL_I2C_Mem_Write()`。读取按 256 字节块的边界拆分，写入按 16 字节页的边界拆分，每页写入后轮询 ACK。本次自检的四个字节位于同一页内。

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
3. 确认 BL24C16F 接到 [I2C4](CM7/Core/Src/i2c.c)，其中 PD12 为 SCL，PD13 为 SDA。两条开漏信号线需要总线上有上拉。确认 EEPROM 已供电、共地，且写保护允许写入。
4. 打开串口终端并复位板卡。自检成功时，预期先看到下列输出，之后约每秒收到一条 `[CM7] System Running...`。运行日志也会在自检失败后继续输出，可根据自检日志区分失败阶段。

```text
BL24C16F driver test start
EEPROM ready
EEPROM read/write OK
BL24C16F driver test done
```

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
