**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 LTDC 与 DMA2D 驱动 RGB 液晶屏显示测试

## 实验目的

在 STM32H757XIH6 的 Cortex-M7（CM7）上，用 LTDC 驱动 800 × 480 的 RGB 液晶屏，用 DMA2D 填充外部 SDRAM 中的帧缓冲区。屏幕循环显示纯色、彩条、横竖屏网格和文字，便于检查颜色顺序、画面边界、坐标方向和字体显示。Cortex-M4（CM4）通过 HSEM 0 参与启动同步，完成 HAL 初始化后进入空循环。

## 观察一轮显示

复位后先出现白屏，约 1 秒后切换到黑屏。按[演示程序](CM7/LCD_DEMO/lcd_demo.c)的设定，一轮共 16 幅画面，停留时间合计 18 秒，实际周期还包括绘制时间。

| 顺序 | 预期画面 | 观察要点 |
|---|---|---|
| 1～12 | 白、黑、蓝、红、品红、绿、青、黄、棕红、灰、浅灰、棕，每色约 1 秒 | 检查整屏颜色是否均匀，蓝、红、绿是否分别出现在第 3、4、6 幅。 |
| 13 | 8 条竖向彩条，约 1 秒 | 从左到右为白、黄、青、绿、品红、红、蓝、黑，每条宽 100 像素。 |
| 14～15 | 横屏和竖屏网格，各约 1 秒 | 检查白色边框、十字线和灰色对角线是否完整。横屏时左上、右上、左下、右下依次为红、绿、蓝、黄。切到竖屏后，红色标记移到屏幕左下角。 |
| 16 | 恢复横屏，白底文字停留约 3 秒 | 检查 32 像素标题 `LTDC RGB DISPLAY`、24、16、12 像素的字符样例和末行的屏幕 ID。随后从白屏重新开始。 |

## 硬件与显示流程

使用带外部 SDRAM 的开发板和时序匹配的 RGB 屏。对照 [CubeMX 工程](STM32H757XIH6.ioc)核对 RGB 数据线。PI14 输出像素时钟，PI12、PI13 分别输出行、场同步信号，PK7 输出数据使能信号。PI11、PH5、PB0 分别控制屏幕供电、复位和背光。

1. [CM7 主程序](CM7/Core/Src/main.c)完成双核同步后初始化 GPIO、USART1、FMC、LTDC 和 DMA2D。[FMC 初始化代码](CM7/Core/Src/fmc.c)调用 `SDRAM_Init()`，为帧缓冲区准备外部存储器。
2. [LTDC 初始化代码](CM7/Core/Src/ltdc.c)给屏幕上电，在引脚切换为 LTDC 复用功能前读取 PJ6、PK2 和 PK6 的电平，得到屏幕 ID。[驱动配置](CM7/BSP/LCD/lcd_ltdc.h)默认启用 `BSP_USE_CUBEMX_LTDC`，使用 CubeMX 设置的 800 × 480 分辨率和约 33.33 MHz 像素时钟。更换屏幕时需核对时序，读取 ID 不会自动切换分辨率。
3. LTDC 第 0 层从 `0xD0000000` 读取 RGB565 像素，每帧占 `800 × 480 × 2 = 768000` 字节。[显示驱动](CM7/BSP/LCD/lcd_ltdc.c)用 DMA2D 完成清屏和矩形填充。竖屏时将逻辑尺寸改为 480 × 800，并将坐标映射回同一块帧缓冲区。
4. [LCD 初始化函数](CM7/BSP/LCD/lcd.c)完成屏幕初始化并通过 USART1 打印 ID。`LCDDemo_Init()` 绘制首帧，主循环调用 `LCDDemo_Run()`，根据 `HAL_GetTick()` 判断何时切换画面。

## 构建与烧录

将 GNU Make 和 Arm GNU Toolchain 加入 `PATH`，在本工程目录运行以下命令。

```sh
make -C Makefile
```

[CM7 Makefile](Makefile/CM7/Makefile) 默认启用 `LCD_DEMO=1`。命令行默认构建与 VS Code 的 [Build All 任务](.vscode/tasks.json)使用不同的 CM4 输出目录。

| 核心 | 命令行默认输出目录 | VS Code 输出目录 | Flash 起始地址 |
|---|---|---|---|
| CM7 | `Makefile/CM7/build-lcd-demo/` | `Makefile/CM7/build-lcd-demo/` | `0x08000000` |
| CM4 | `Makefile/CM4/build/` | `Makefile/CM4/build-lcd-demo/` | `0x08100000` |

启用双核启动，分别烧录 `STM32H757XIH6_CM7.hex` 和 `STM32H757XIH6_CM4.hex`。手动烧录 `.bin` 时指定表中的起始地址。在 VS Code 中可运行 `Flash 027 LCD Demo (CM7 + CM4)`，该任务会先构建两份固件，再调用 [J-Link 脚本](.vscode/flash-lcd-demo.jlink)烧录并复位运行。使用前按本机安装位置调整任务中的 J-Link 路径。使用 [Cortex-Debug](.vscode/launch.json) 时也需核对 `serverpath`，停在 CM7 的 `main` 后继续运行。

## 串口辅助检查

将 PA9（USART1 TX）接到 3.3 V USB 转串口模块的 RX 并共地，终端设为 `115200 8N1`，关闭硬件流控。默认演示启动时输出一次 `LCD ID:XXXX`，其中 `XXXX` 为四位十六进制数，可与文字页末行核对。若背光已亮但画面异常，先检查屏幕时序和 SDRAM 初始化。

如需单独验证串口，执行 `make -C Makefile LCD_DEMO=0`，烧录 `Makefile/CM7/build/` 下的 CM7 固件并保留 CM4 固件。此时主循环约每秒打印一行 `[CM7] System Running...`，不播放测试画面。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
