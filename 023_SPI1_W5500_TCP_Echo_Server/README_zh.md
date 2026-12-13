**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 SPI1 驱动 W5500 实现 TCP 回显服务器实验

## 实验目的

用电脑向开发板发送一段 TCP 数据，检查返回的字节是否与原始数据一致。Cortex-M7（CM7）通过 SPI1 驱动 W5500，在 Socket 0 上监听连接。Cortex-M4（CM4）通过 HSEM 0 参与启动同步，完成 HAL 初始化后进入空循环。

仓库只提供空白配置模板。未配置时仍可编译双核固件，CM7 会提示缺少配置并停止网络初始化。完成本地配置并重新编译后，复位即可自动启动服务。串口只输出诊断状态和字节数，TCP 客户端会收到原始数据，请使用无敏感信息的测试内容。

## 硬件连接

按下表连接 W5500 模块和开发板，按模块规格供电并共地。将模块和电脑接入同一实验网络。

| STM32 引脚 | W5500 信号 | 用途 |
|---|---|---|
| PA4 | CS | 软件片选，低电平有效 |
| PA5 | SCK | SPI1 时钟 |
| PA6 | MISO | 模块向 CM7 发送数据 |
| PA7 | MOSI | CM7 向模块发送数据 |
| PB7 | RST | 硬件复位，低电平有效 |

将 USART1 TX（PA9）接到 3.3 V USB 转串口模块的 RX 并共地。仅查看日志时可不接 PA10。终端设为 `115200 8N1`，关闭硬件流控。

## 构建前配置网络

在本实验目录内复制 [Application/w5500_config.example.h](Application/w5500_config.example.h)，将副本命名为 `Application/w5500_config.h`。只编辑副本，在各条 `#define` 后填写本次实验的参数。保留模板为空，避免将本地信息带入仓库。

| 宏 | 填写内容 | 格式 |
|---|---|---|
| `W5500_BOARD_IP` | 板卡的静态 IPv4 地址，选择与电脑同网段且未被占用的地址 | 4 个十进制字节 |
| `W5500_NETMASK` | 实验网络的子网掩码 | 4 个十进制字节 |
| `W5500_GATEWAY` | 实验网络的网关地址 | 4 个十进制字节 |
| `W5500_MAC` | 局域网内唯一的板卡单播 MAC 地址 | 6 个字节，十六进制数需加 `0x` 前缀 |
| `W5500_TCP_PORT` | TCP 客户端连接的监听端口 | 1 到 65535 之间的十进制整数 |

多字节字段按网络顺序填写，各字节用英文逗号分隔，不加引号、花括号或分号。十进制字节范围为 0 至 255，不带前导零。本实验无需填写电脑地址或 DNS 服务器。

[初始化代码](Application/w5500_port.c) 在编译时读取本地配置。修改配置后需重新构建并烧录 CM7。Git 已忽略本地头文件和构建目录。配置后的固件含有网络参数，请勿分享。需要重新生成脱敏固件时，移除本地头文件，清空两个核心的 `build/` 目录后重新构建。

## 构建与烧录

将 GNU Make 和 Arm GNU Toolchain（`arm-none-eabi-gcc`、`arm-none-eabi-objcopy`、`arm-none-eabi-size`）加入 `PATH`。在本实验目录执行以下命令，或在 VS Code 中运行 [Build All](.vscode/tasks.json)。

```sh
make -C Makefile
```

[CM7 Makefile](Makefile/CM7/Makefile) 编译应用层、SPI1 驱动和随工程提供的 [WIZnet ioLibrary](Middlewares_User/ioLibrary_Driver/UPSTREAM.txt)。单独构建时可运行 `make -C Makefile/CM7` 或 `make -C Makefile/CM4`。各目录生成同名的 `.elf`、`.hex` 和 `.bin` 文件。

| 核心 | 输出文件名（不含扩展名） | Flash 起始地址 |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

启用双核启动，通过 SWD 将两份固件写入各自的 Flash 区域。分开烧录时保留已写入的区域。打开串口终端后复位板卡。

## 验证 TCP 回显

[CM7 入口](CM7/Core/Src/main.c) 初始化 GPIO、USART1 和 SPI1 后调用 `W5500Demo_Run()`。检查串口输出中的版本寄存器值 `0x04`、Socket 0 收发缓冲区各 2 KB、网络参数回读结果和 PHY 链路状态。

看到 `TCP server listening` 后，用 TCP 客户端连接本地头文件中指定的板卡地址和端口。保持连接，发送 ASCII 文本 `hello`，关闭自动追加换行。客户端应收到相同的 5 个字节。若程序一次读完并发回全部数据，串口显示以下内容。

```text
Socket status: ESTABLISHED
Received 5 bytes, sent 5 bytes
```

[回显循环](Application/w5500_demo.c) 每次最多读取 256 字节，每轮末尾延时 10 ms。长数据可能分多次返回，请按顺序拼接后比较。串口计数便于观察收发过程，最终以客户端收到的内容为准。

## 故障排查

- **提示 `Missing Application/w5500_config.h`** 时检查副本路径和文件名，填写全部五项后重新编译并烧录 CM7。
- **已监听但无法连接** 时检查网线、PHY 链路、双方地址和掩码，以及客户端使用的端口。
- **断开后无法重连** 时观察 Socket 状态。程序确认 `CLOSED` 后会尝试重新监听，遇到 `CLOSE_WAIT` 时仅打印状态。若持续停在该状态，可复位板卡后重试。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
