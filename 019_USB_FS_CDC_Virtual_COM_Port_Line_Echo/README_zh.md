**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 USB FS CDC 虚拟串口行回显实验

## 实验目的

CM7 通过 USB OTG FS 将开发板枚举为 CDC 虚拟串口。主机发送以 CRLF 结尾的一行文本后，设备返回负载的字节数和原始内容。USART1 约每秒打印一行运行日志，可用于排查启动问题。

## 外设与启动

| 接口 | 引脚 | 用途 |
|---|---|---|
| USB OTG FS | PA12（D+）、PA11（D−） | 全速 CDC 设备，使用片上 PHY |
| USART1 | PA9（TX）、PA10（RX） | 独立运行日志，115200 波特率 |

[CM7 主程序](CM7/Core/Src/main.c) 通过 HSEM 0 完成双核启动同步，由 CM7 初始化 USB 栈、CDC 接口及 USART1。[时钟配置](CM7/USB_DEVICE/Target/usbd_conf.c) 从 PLL1 的 Q 输出为 USB 提供时钟。工程使用 25 MHz HSE 旁路输入，经 PLL1 得到 240 MHz 系统时钟和 48 MHz USB 时钟。板卡须按该配置提供外部时钟。

## 收发流程

1. [USB 设备层](CM7/USB_DEVICE/App/usb_device.c) 注册 CDC 类并启动设备。主机完成配置、CDC IN 端点空闲后，主循环发送一次 `STM32H757 USB VCP Ready` 和输入提示。
2. [CDC 接收回调](CM7/USB_DEVICE/App/usbd_cdc_if.c) 把收到的字节交给 [USB VCP 接收逻辑](BSP/USB/usb_vcp.c)。收到连续的 `\r\n` 后才标记一行完成，即使这两个字节分属不同的 USB 包也可以识别。
3. CM7 每约 10 ms 轮询一次。可发送且存在完整行时，用 `USBVCP_GetLine()` 取走负载，再向同一虚拟串口发送 `RX LEN: <字节数>` 和原始内容。计数不含行尾，使用 UTF-8 时一个汉字通常占多个字节。

接收逻辑只暂存一条完整行，主循环取走前会忽略后续字节。单行有效负载请控制在 198 字节以内，并等上一条回显返回后再发下一条。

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

1. 确认板卡启用了两个核心的启动，通过 SWD 将两份固件烧录到各自的 Flash 区域。分开烧录时，避免第二次擦除第一份固件。
2. 用支持数据传输的线连接板上接到 PA11 / PA12 的 USB 口与电脑。打开新枚举出的虚拟串口，关闭终端的本地回显，将发送行尾设为 **CRLF**。若未看到启动提示，可直接发一行测试，提示可能已在打开终端前发出。
3. 发送 `hello` 并附带 CRLF，预期收到以下内容。仅发送 LF 或 CR 时不会完成该行。

```text
RX LEN: 5
hello
```

需要独立观察 MCU 是否进入主循环时，将 PA9 接到 3.3 V USB 转串口模块的 RX 并共地。终端设为 115200、8 数据位、无校验、1 停止位、无流控。预期约每秒收到一行 `[CM7] System Running...`。如运行日志正常但主机没有枚举新端口，检查 USB 口是否接到目标芯片、数据线以及 HSE 输入。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
