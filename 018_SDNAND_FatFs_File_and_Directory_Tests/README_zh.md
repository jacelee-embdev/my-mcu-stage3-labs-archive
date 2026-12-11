**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 SD NAND 上的 FatFs 文件与目录操作实验

## 实验目的

CM7 通过 SDMMC2 访问 SD NAND，在 FatFs 卷上执行九项测试。程序先挂载卷、查询剩余空间，再创建文件、校验回读内容、遍历目录并清理测试文件。USART1 输出每项测试的结果和最终统计。每次启动只运行一轮。

> **仅使用允许丢失数据的测试介质。** 首次挂载返回 `FR_NO_FILESYSTEM` 时，程序会自动调用 `f_mkfs()` 尝试按 FAT32 格式化卷并重新挂载。即使挂载成功，测试也会覆盖或删除同名文件。请在上电前备份重要数据。

## 接口与启动

[CM7 主程序](CM7/Core/Src/main.c) 使用 HSI 和 PLL1 将系统时钟配置为 480 MHz，通过 HSEM 0 唤醒 CM4。CM7 初始化 GPIO 和 USART1，调用 [`MX_FATFS_Init()`](CM7/FATFS/App/fatfs.c) 注册磁盘驱动。注册成功后，[`SDNAND_Init()`](BSP/SDNAND/sdnand.c) 初始化 SD NAND。两步均成功后，CM7 调用 [`FATFS_RunAllTests()`](BSP/FATFS/bsp_fatfs_test.c)。

[SDMMC2](CM7/Core/Src/sdmmc.c) 使用四位数据总线。FatFs 通过 [磁盘接口](CM7/FATFS/Target/sd_diskio.c) 读写逻辑块。[配置文件](CM7/FATFS/Target/ffconf.h) 关闭了长文件名支持，测试使用 8.3 短文件名。

| 信号 | CK | CMD | D0 | D1 | D2 | D3 |
|---|---|---|---|---|---|---|
| 引脚 | PD6 | PA0 | PB14 | PB15 | PB3 | PB4 |

## 测试顺序与判据

| 串口标签 | 测试内容 |
|---|---|
| `mount` | 立即挂载卷。仅在无法识别文件系统时尝试格式化。 |
| `f_getfree` | 查询空闲簇数，打印总容量、剩余容量和每簇扇区数。 |
| `write/read` | 创建或覆盖 `TST01.TXT`，关闭后重新打开，比较回读文本和原文。 |
| `append/sync` | 在文件末尾追加一行并调用 `f_sync()`。 |
| `f_printf` | 向同一文件追加格式化文本，计数值为 42。 |
| `seek/truncate` | 在 `TST02.TXT` 的偏移 10 处读出 `ABCD`，再截断至 10 字节，核对剩余内容为 `0123456789`。 |
| `mkdir/readdir` | 创建或复用 `TSTDIR`，写入 `TSTDIR/TST02.TXT` 并列出目录项。 |
| `stat/rename` | 查询 `TST01.TXT` 的大小，将其改名为 `TST01.BAK`。 |
| `unlink/cleanup` | 尝试删除改名后的文件、子目录中的文件、子目录和根目录下的 `TST02.TXT`。 |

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
3. 打开串口终端后复位板卡，从 `FatFS Test Start` 开始查看各项结果。全部通过时，日志末尾应包含以下内容。

```text
[PASS] stat/rename
[PASS] unlink/cleanup
======== FatFS Test ALL PASS ========
[CM7] System Running...
```

挂载最终失败时会输出 `FatFS Test Abort`，其余八项跳过。挂载成功后，单项失败会打印 `[FAIL]` 和 FatFs 返回码，后续测试仍会执行。排查时优先查看第一条失败记录，因为多项测试共用同一个文件。

清理函数没有检查最后三次删除的返回值。如需确认介质已清理，请再查看卷上的目录项。主循环约每秒输出一次 `System Running...`，这行日志仅说明程序进入了主循环。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
