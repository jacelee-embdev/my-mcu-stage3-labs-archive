**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 LVGL RGB 液晶屏触摸动效实验

## 实验目的

本实验将 LVGL 9.3.0 接入 STM32H757XIH6 的 800 × 480 RGB 电容触摸屏。Cortex-M7（CM7）运行“动效实验室”，用触摸开关、模式按钮和速度滑块控制“轨迹小球”与“呼吸灯”。Cortex-M4（CM4）通过 HSEM 0 参与启动同步，完成 HAL 初始化后进入空循环。显示和触摸硬件沿用工程 028 的配置。 [工程 028 触摸画板](../028_RGB_LCD_Multi_Touch_Drawing/README_zh.md)

## 硬件与接线

使用带外部 SDRAM 的开发板，以及与当前 800 × 480 时序匹配的 RGB 电容触摸屏。显示数据线和板级参数以工程中的 CubeMX 配置为准。 [CubeMX 工程](STM32H757XIH6.ioc)

| 功能 | 引脚 | 说明 |
|---|---|---|
| 触摸 I²C | PB10、PB11 | 软件 I²C 的 SCL 和 SDA |
| 触摸控制 | PB12、PB5 | 触摸控制器的 RESET 和 INT |
| 液晶屏控制 | PI11、PH5、PB0 | 屏幕供电、复位和背光 |
| LTDC 时序 | PI14、PI12、PI13、PK7 | 像素时钟、行同步、场同步和数据使能 |
| USART1 日志 | PA9 | 接 3.3 V USB 转串口模块的 RX 并共地，设为 `115200 8N1`，关闭硬件流控 |

## 显示、触摸与动画

1. CM7 初始化 FMC 和外部 SDRAM，再配置 LTDC 和 DMA2D。LTDC 第 0 层从 `0xD0000000` 读取 RGB565 帧缓冲区。 [CM7 入口](CM7/Core/Src/main.c) · [LTDC 配置](CM7/Core/Src/ltdc.c)
2. LVGL 使用 `HAL_GetTick()` 作为毫秒时基，由主循环调用 `lv_timer_handler()`。显示端在 AXI SRAM 的 `.lvgl_draw` 段放置一个 320,000 字节的局部绘制缓冲区。横屏刷新时，DMA2D 将更新区域复制到 SDRAM 中的帧缓冲区，随后回调通知 LVGL 可以复用缓冲区。 [LVGL 入口](CM7/Application/app_lvgl.c) · [显示接口](CM7/BSP/LVGL/lv_port_disp.c)
3. 触摸驱动依次尝试 GT9xxx 和 FT5206 系列。输入接口将第一个有效触点的位置和按下状态交给 LVGL，并用最后一个有效坐标报告释放事件。 [触摸驱动](CM7/BSP/TOUCH/touch.c) · [LVGL 输入接口](CM7/BSP/LVGL/lv_port_indev.c)
4. 动画定时器的周期设为 33 ms。程序按经过的时间和当前速度推进动画，并请求重绘可见的预览区域。呼吸灯的亮度变化绘制在屏幕上。 [界面与动画源码](CM7/Application/app_ui.c)

## 构建与烧录

将 GNU Make 和 Arm GNU Toolchain 加入 `PATH`，在工程目录执行以下命令。工程已包含 LVGL 源码、配置和中文界面字形。 [CM7 构建配置](Makefile/CM7/lvgl.mk) · [LVGL 配置](CM7/Middlewares_User/LVGL/GUI/lvgl/lv_conf.h)

```sh
make -C Makefile
```

| 核心 | 命令行输出目录 | VS Code 输出目录 | Flash 起始地址 |
|---|---|---|---|
| CM7 | `Makefile/CM7/build-lcd-demo/` | `Makefile/CM7/build-lcd-demo/` | `0x08000000` |
| CM4 | `Makefile/CM4/build/` | `Makefile/CM4/build-lcd-demo/` | `0x08100000` |

启用双核启动，并分别烧录 `STM32H757XIH6_CM7.hex` 与 `STM32H757XIH6_CM4.hex`。若烧录 `.bin`，使用表中的起始地址。VS Code 任务 `Flash 029 LVGL Touch Animation (CM7 + CM4)` 会先构建两份固件，再调用 J-Link 烧录和复位。使用前将任务中的 J-Link 路径和调试配置中的 `serverpath` 改为本机路径。 [VS Code 任务](.vscode/tasks.json) · [烧录脚本](.vscode/flash-lcd-demo.jlink) · [调试配置](.vscode/launch.json)

## 上板检查

| 操作 | 预期现象 |
|---|---|
| 复位开发板 | 显示“动效实验室”首页，两项动效均处于停止状态。 |
| 打开“轨迹小球”的开关，点卡片进入详情 | 小球开始移动，可在“环绕”和“往返”之间切换，并拖动滑块将速度设为 0.5× 至 2.0×。 |
| 打开“呼吸灯”，在详情页切换模式 | “呼吸”模式的亮度周期变化，“常亮”模式保持亮度，速度滑块在常亮时禁用。 |
| 返回首页，点“全部暂停” | 小球停在当前位置，呼吸灯关闭。 |

启动时可通过 USART1 查看 `LCD ID:XXXX`，GT9xxx 探测时还会输出 `CTP ID:` 和读取到的产品标识。如果触摸输入初始化失败，界面仍会显示，并提示“触摸未连接”。

## 第三方组件

工程内附 LVGL 9.3.0 的许可证，以及中文界面字形所用的 Noto Sans SC 的 SIL Open Font License。 [LVGL 许可证](CM7/Middlewares_User/LVGL/GUI/lvgl/LICENCE.txt) · [字形许可证](CM7/Application/app_ui_font_OFL.txt)

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
