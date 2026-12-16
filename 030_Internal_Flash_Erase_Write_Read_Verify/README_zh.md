**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 片内 Flash 擦除、写入与读回校验实验

> **运行前请备份数据。** 每次启动时，CM7 通过检查后会擦除 Bank 1 的整个第 7 扇区（`0x080E0000`～`0x080FFFFF`，共 128 KiB）。随后只写入起始的 32 字节。请确认整个扇区可供实验使用，尤其要检查是否存有配置、校准值或其他固件。复位会再次触发测试。

## 实验流程

[CM4](CM4/Core/Src/main.c) 通过硬件信号量 HSEM 0 与 CM7 完成启动同步，随后进入空循环。[CM7](CM7/Core/Src/main.c) 初始化 GPIO 和 USART1 后，在进入主循环前调用一次 [`App_FlashWriteReadTest()`](CM7/Application/app.c)。串口按执行顺序报告以下步骤。

1. **检查地址范围。** [CM7 链接脚本](Makefile/CM7/stm32h757xx_flash_CM7.ld) 为 Flash 配置了完整的 1024 KiB。若加载镜像的结束地址 `__data_source_end` 大于 `0x080E0000`，或检测到 Bank 交换，程序会在解锁前退出测试。这项检查无法判断扇区中是否另存了用户数据。
2. **擦除并检查。** CM7 解锁 Flash，调用 `HAL_FLASHEx_Erase()` 擦除一个扇区，再读取起始的 8 个 32 位字。只有这 8 个值全为 `0xFFFFFFFF` 才继续写入。擦除检查只覆盖这 32 字节。
3. **写入并上锁。** CM7 调用 `HAL_FLASH_Program()`，以 `FLASH_TYPEPROGRAM_FLASHWORD` 一次写入一个 256 位 Flash 字。自尝试解锁起，各条退出路径都会尝试重新上锁。
4. **逐字比对。** 写入和上锁均成功后，CM7 每隔 4 字节读出一个值，与测试数组逐项比较。若启用了 D-Cache，程序会在擦除检查和写后读回之前分别使对应缓存行失效。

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

1. 确认测试扇区的数据可以擦除，并启用双核启动。用 SWD 将两个镜像烧录到表中对应的地址。分开烧录时，保留先前写入的镜像。
2. 将 USART1 TX（PA9）接到 3.3 V USB 转串口模块的 RX，并共地。仅查看日志时可不接 PA10。串口设为 115200 波特率、8 数据位、无校验、1 停止位、无硬件流控。
3. 先打开串口终端，再复位并运行程序。若调试器停在 `main`，请继续运行。成功时应看到以下输出。

```text
Flash test | Bank 1 | Sector 7 | 0x080E0000
Flash unlock OK
Flash erase OK, read=0xFFFFFFFF
Flash program OK
Flash lock OK
Address      Write       Read        Result
0x080E0000   12345678    12345678    PASS
0x080E0004   11223344    11223344    PASS
0x080E0008   55667788    55667788    PASS
0x080E000C   AABBCCDD    AABBCCDD    PASS
0x080E0010   87654321    87654321    PASS
0x080E0014   ABCDEF01    ABCDEF01    PASS
0x080E0018   13572468    13572468    PASS
0x080E001C   24681357    24681357    PASS
Flash Write Read Test PASS

[CM7] System Running...
```

## 如何判断结果

以 `Flash Write Read Test PASS` 为成功标志。若有读回值不符，查看标为 `FAIL` 的行，对照地址、写入值和实测值。若测试提前结束，请从第一条 `FAIL:` 日志定位失败步骤。此时可能仍会看到 `Flash lock OK`，它只表示上锁成功。

测试函数返回后，主循环约每秒输出一次 `[CM7] System Running...`。这行日志只说明主循环正在运行。如果打开终端时只看到这一行，说明可能已错过启动日志。确认可以再次擦除整个扇区后，再复位查看。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
