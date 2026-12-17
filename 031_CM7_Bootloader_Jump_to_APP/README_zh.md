**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 Bootloader 跳转到 APP 实验

复位后，CM7 先运行 Bootloader，检查片内 Flash 中的应用向量表，再跳转到 CM7 APP 的复位入口。CM4 从自己的 APP 启动，进入 STOP 模式，等 CM7 APP 唤醒。通过一路 USART1 就能观察到向量检查、应用启动和双核运行三个阶段。

## 构建三份固件

将 GNU Make 和 Arm GNU Toolchain（`arm-none-eabi-gcc`、`arm-none-eabi-objcopy`、`arm-none-eabi-size`）加入 `PATH`。在本实验目录依次执行以下命令。

```sh
make -C 01_Bootloader/Makefile
make -C 02_APP/Makefile
```

第一条命令只构建 [CM7 Bootloader](01_Bootloader/README_zh.md)，第二条命令构建 [CM4 和 CM7 两份 APP](02_APP/README_zh.md)。每个输出目录都有 `.elf`、`.hex` 和 `.bin` 文件。**两份 CM7 固件都叫 `STM32H757XIH6_CM7`，请按所在目录区分。**

| 固件 | 输出路径（省略扩展名） | Flash 起始地址 | 分配空间 |
|---|---|---|---:|
| CM7 Bootloader | `01_Bootloader/Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` | 128 KiB |
| CM7 APP | `02_APP/Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08020000` | 896 KiB |
| CM4 APP | `02_APP/Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` | 1024 KiB |

使用 VS Code 时，分别打开 `01_Bootloader` 和 `02_APP` 运行 `Build All`。本层的默认任务只用本机 GCC 编译当前文件。

## 存储分布图

CM7 Bootloader 和 CM7 APP 共用 Bank 1，CM4 APP 独占 Bank 2。

![STM32H757XIH6 的 Bootloader 与双核 APP 存储分布图](存储分布图.png)

[查看原图](存储分布图.png) · [下载 draw.io 源文件](存储分布图.drawio)

## 烧录与观察

1. 确认板卡启用双核启动，CM7 从 `0x08000000` 启动，CM4 从 `0x08100000` 启动。通过 SWD 写入表中三份固件。`.hex` 自带地址，使用 `.bin` 时按表指定地址。分次烧录时只擦除目标区域，保留已写入的固件。CM4 只烧录 `02_APP` 下的镜像。
2. 将 PA9（USART1 TX）接到 3.3 V USB 转串口模块的 RX，并共地。只看日志时可不接 PA10。将终端设为 115200 波特率、8 数据位、无校验、1 停止位、无硬件流控。
3. 打开终端，复位整板并让程序连续运行。默认配置下应先看到前三行，再看到两个核的周期日志。后两行的先后顺序可能变化。

```text
[Bootloader] Checking CM7 APP...
[Bootloader] Vectors OK. Jumping to CM7 APP...
[CM7] APP started.
[CM7] System Running...
[CM4] System Running...
```

CM7 每次打印后延时 5 秒，CM4 延时 10 秒。观察至少 20 秒，确认两种前缀都重复出现。

## 从日志定位启动阶段

- **出现 `Invalid CM7 APP. Waiting for reset.`** 时，[跳转函数](01_Bootloader/CM7/Bootloader/bootloader.c)读到的初始栈指针或复位向量不符合要求。核对 `0x08020000` 处的前两个字，确认写入的是 CM7 APP，修正后复位。Bootloader 不会自动重试。
- **停在 `Vectors OK.`** 时，只能确认入口检查通过。该检查不覆盖整个镜像。先确认 CM7 APP 已完整写入，再检查 APP 的向量表偏移和 CM4 启动状态。可在 CM7 APP 的 `Reset_Handler` 和 `main` 设置断点，区分跳转与双核同步问题。
- **看到 `[CM7] APP started.`** 表示 CM7 APP 已重新初始化 USART1。此后两个核通过 HSEM 1 互斥发送日志。若只有 CM7 输出，优先核对 CM4 的固件来源和运行状态。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
