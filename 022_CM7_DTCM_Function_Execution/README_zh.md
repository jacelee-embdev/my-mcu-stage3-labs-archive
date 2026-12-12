**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 DTCM 函数执行实验

## 实验目的

把 CM7 的两个示例函数放入 `.RamFunc` 段。固件烧录到 Flash，复位时启动代码将该段复制到 DTCM。通过 USART1 对比普通函数和 RAM 函数的入口地址，并观察 PB1 上的 LED，理解链接时的加载地址与运行地址如何配合。

## 链接与启动

[CM7 Flash 链接脚本](Makefile/CM7/stm32h757xx_flash_CM7.ld) 用 `>RAM AT> FLASH` 指定 `.RamFunc` 的地址。本工程的 `RAM` 区域是 128 KiB DTCM，范围为 `0x20000000` 至 `0x2001FFFF`。

| 链接符号 | 含义 |
|---|---|
| `_siramfunc` | 函数段在 Flash 镜像中的加载起始地址 |
| `_sramfunc` | 函数段在 DTCM 中的运行起始地址 |
| `_eramfunc` | 函数段在 DTCM 中的结束边界 |

[CM7 启动汇编](Makefile/CM7/startup_stm32h757xx_CM7.s) 在调用 `main()` 前，将这段机器码从 Flash 复制到 DTCM。随后 [CM7 主程序](CM7/Core/Src/main.c) 完成双核启动同步，初始化 GPIO 和 USART1。

## 地址检查与 LED 翻转

[应用代码](Application/ram.c) 打印普通函数 `RAM_GetFlashSelfAddress()` 和两个用 `__RAM_FUNC` 标记的函数入口。判断依据是地址是否落在 DTCM 范围内。启动日志的 `OK` 对应地址检查成功，实际的 LED 翻转在后续主循环中执行。

主循环调用 `RAM_RunLoopTask()`，由它进入位于 DTCM 的 `RAM_ToggleLed()`，再延时 500 ms。该函数调用的 `HAL_GPIO_TogglePin()` 仍位于普通 Flash 代码段。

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
3. 先打开终端，再复位板卡。地址随构建变化，串口预期显示以下地址范围。

```text
===== RAM Execute Demo =====
Flash function addr : 0x08...... [Flash]
RAM function addr   : 0x200..... [RAM]
RAM_ToggleLed addr  : 0x200..... [RAM]
```

正常运行时，PB1 的 LED 约每 500 ms 翻转一次。若出现 `.RamFunc not in RAM`，可用 `arm-none-eabi-objdump -h Makefile/CM7/build/STM32H757XIH6_CM7.elf` 查验 `.RamFunc` 的 VMA（运行地址）和 LMA（加载地址），再检查实际烧录的 CM7 镜像及启动复制代码。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
