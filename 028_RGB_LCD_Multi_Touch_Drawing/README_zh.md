**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 RGB 液晶屏多点触摸画板实验

## 实验目的

在[工程 027 的 RGB 液晶屏显示测试](../027_LTDC_DMA2D_RGB_LCD_Display_Test/README_zh.md)基础上，使用电容触摸屏绘制手指轨迹。Cortex-M7（CM7）轮询触摸控制器，将触点坐标映射到 800 × 480 的白色画板上，用红色笔迹连接连续采样的位置。Cortex-M4（CM4）通过 HSEM 0 参与启动同步，完成 HAL 初始化后进入空循环。

复位后，画板保持白色，等待手指输入。先用单指检查位置和方向，再用多指检查能否同时画出多条轨迹。

## 硬件连接

使用带外部 SDRAM 的 STM32H757XIH6 开发板和时序匹配的 RGB 电容触摸屏。显示数据和触摸坐标分别通过两组信号传输。请对照 [CubeMX 工程](STM32H757XIH6.ioc)核对 RGB 数据线，并按[软件 I²C 驱动](CM7/BSP/TOUCH/ctiic.c)核对触摸接口。

| 功能 | 引脚 | 用途 |
|---|---|---|
| 触摸通信 | PB10、PB11 | 用 GPIO 模拟 I²C，分别接 SCL 和 SDA |
| 触摸控制 | PB12、PB5 | 分别接触摸控制器的 RESET 和 INT，程序通过轮询读取坐标 |
| 屏幕控制 | PI11、PH5、PB0 | 分别控制液晶屏供电、复位和背光 |
| LTDC 时序 | PI14、PI12、PI13、PK7 | 分别输出像素时钟、行同步、场同步和数据使能信号 |
| USART1 日志 | PA9 | 接 3.3 V USB 转串口模块的 RX 并共地，终端设为 `115200 8N1`，无硬件流控 |

## 从触点到笔迹

1. [CM7 主程序](CM7/Core/Src/main.c)初始化 GPIO、USART1、FMC、LTDC 和 DMA2D。[FMC 初始化代码](CM7/Core/Src/fmc.c)调用 `SDRAM_Init()`，LTDC 第 0 层从外部 SDRAM 的 `0xD0000000` 读取 RGB565 像素。
2. [LTDC 初始化代码](CM7/Core/Src/ltdc.c)在引脚切换为显示功能前读取 PJ6、PK2 和 PK6 的电平，得到屏幕 ID。当前使用 CubeMX 配置的 800 × 480 分辨率和约 33.33 MHz 像素时钟，读取 ID 不会自动改变显示时序。
3. [触摸画板](CM7/Application/app_rgb_touch.c)调用 `LCD_Init()` 后初始化触摸接口。[触摸驱动](CM7/BSP/TOUCH/touch.c)先尝试 [GT9xxx](CM7/BSP/TOUCH/gt9xxx.c)，未识别时再尝试 [FT5206 或 FT5426](CM7/BSP/TOUCH/ft5206.c)，并选用对应的扫描函数。
4. `AppRgbTouch_Poll()` 检查各触点的状态和坐标。对每个有效触点，程序记住上一次的位置，沿两点间的路径连续调用 [`LCD_FillCircle()`](CM7/BSP/LCD/lcd.c)，用半径为 2 像素的红色实心圆画出笔迹。检测到抬手后，程序清除该触点的历史位置，已画出的线条仍保留在画板上。
5. 每轮处理结束后，主循环延时 5 ms。驱动在空闲时会减少读取次数，绘图和通信也需要时间，因此实际采样间隔会随运行状态变化。

应用默认处理最多 5 个触点。屏幕 ID 为 `0x1018` 时，应用最多检查 10 个触点。GT9xxx 驱动仅对产品 ID 为 `9271` 的控制器启用 10 点读取，FT 系列驱动最多读取 5 点。实际可同时绘制的点数受屏幕和控制器共同限制。

## 构建与烧录

将 GNU Make 和 Arm GNU Toolchain 加入 `PATH`，在本工程目录执行以下命令。

```sh
make -C Makefile
```

命令行默认构建与 VS Code 的 [Build All 任务](.vscode/tasks.json)使用不同的 CM4 输出目录。

| 核心 | 命令行默认输出目录 | VS Code 输出目录 | Flash 起始地址 |
|---|---|---|---|
| CM7 | `Makefile/CM7/build-lcd-demo/` | `Makefile/CM7/build-lcd-demo/` | `0x08000000` |
| CM4 | `Makefile/CM4/build/` | `Makefile/CM4/build-lcd-demo/` | `0x08100000` |

启用双核启动，分别烧录 `STM32H757XIH6_CM7.hex` 和 `STM32H757XIH6_CM4.hex`。使用 `.bin` 时按表格指定起始地址。在 VS Code 中可运行 `Flash 028 RGB Touch (CM7 + CM4)`，该任务先构建两份固件，再调用 [J-Link 脚本](.vscode/flash-lcd-demo.jlink)烧录并复位运行。使用前按本机安装位置调整任务中的 J-Link 路径。使用 [Cortex-Debug](.vscode/launch.json) 时核对 `serverpath`，停在 CM7 的 `main` 后继续运行。

## 上板检查

打开串口终端并复位。CM7 输出 `LCD ID:XXXX`，其中 `XXXX` 为四位十六进制屏幕 ID。探测 GT9xxx 时还会打印 `CTP ID:` 和读到的产品标识。触摸初始化成功后，串口输出 `Touch OK, white canvas ready.`。

| 操作 | 预期现象 |
|---|---|
| 在屏幕中央按住并向右、向下滑动 | 红线跟随手指转向，可据此检查两轴是否互换或反向。 |
| 抬起所有手指，稍停后在另一处继续画 | 新笔迹从新的落点开始，两段之间没有连接线。 |
| 两指在不同位置同时平行滑动 | 画板上出现两条对应的红色轨迹。 |
| 复位开发板 | 旧笔迹清空，重新显示白色画板。 |

若屏幕显示红色 `TOUCH INIT FAIL`，先核对触摸控制器型号、PB10 和 PB11 的接线以及 PB12 的复位信号。若有成功日志但轨迹偏移，检查屏幕方向、分辨率和对应驱动中的坐标映射。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
