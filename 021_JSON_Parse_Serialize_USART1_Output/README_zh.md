**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 JSON 解析、序列化与 USART1 输出实验

## 实验目的

在 CM7 上解析内置 JSON 样例，校验字符串、数字和布尔值字段，构造新的 JSON 对象并序列化为紧凑文本。通过 USART1 检查输出的字段值和类型。示例中的温度值来自固件内的常量。

## 程序流程

[CM7 主程序](CM7/Core/Src/main.c) 使用 HSI 和 PLL1 配置 480 MHz 系统时钟，通过 HSEM 0 完成双核启动同步。初始化 GPIO 和 USART1 后，调用 [`App_RunJsonDemo()`](Application/app.c) 一次。

1. 通过 [`cjson_parse()`](Middlewares_User/cjson/cjson.c) 解析样例 `{"device":"STM32H7","temp":36.5,"online":true}`。读取 `device`、`temp` 和 `online`，依次检查它们是否为字符串、数字和布尔值。
2. 新建输出对象，添加 `status` 并设为 `"ok"`，随后把解析结果写入 `echo_device`、`echo_temp` 和 `echo_online`，保留原有的 JSON 类型。
3. 使用 `cjson_print_buffered()` 将对象序列化到 256 字节的发送缓冲区，其中预留两个字节存放 CRLF。追加行尾后，通过阻塞式 `HAL_UART_Transmit()` 发送。
4. 释放输入和输出 JSON 树。主程序根据 [返回状态](Application/app.h) 决定是否继续。成功后每秒输出一次运行日志，失败时进入 `Error_Handler()`。

CM7 的 Makefile 编译应用和 JSON 中间件，并通过 `-u _printf_float` 启用 Newlib Nano 浮点格式化，以支持序列化时的 `%g`。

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
3. **先打开串口终端，再复位开发板。** JSON 在启动时立即发送一次，预期如下。

```text
{"status":"ok","echo_device":"STM32H7","echo_temp":36.5,"echo_online":true}
[CM7] System Running...
```

检查 `echo_temp` 为数值 `36.5`，`echo_online` 为布尔值 `true`，二者均无引号。后续应约每秒出现一行 `System Running...`。如果已看到运行日志，可以保持终端打开再复位，以捕获启动时发送的 JSON。如果两种输出都没有，检查 PA9 到模块 RX 的接线、共地、串口设置以及双核是否已启动。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
