**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 Bootloader 向量检查与跳转

本目录生成三份实验固件中的第一份。CM7 从 `0x08000000` 启动，在 [main.c](CM7/Core/Src/main.c) 中初始化时钟、GPIO 和 USART1，然后调用 `Bootloader_JumpToApp()`。Bootloader 关闭了 `DUAL_CORE_BOOT_SYNC_SEQUENCE`，由 [CM7 APP](../02_APP/README_zh.md) 负责唤醒 CM4。完整烧录步骤见[实验说明](../README_zh.md)。

## 检查应用入口

[链接脚本](Makefile/CM7/stm32h757xx_flash_CM7.ld)将 Bootloader 限制在 Bank 1 的前 128 KiB。[bootloader.h](CM7/Bootloader/bootloader.h) 定义了紧随其后的应用区和 DTCM 边界。[Bootloader_CheckApp()](CM7/Bootloader/bootloader.c) 在释放串口之前检查两个 32 位字。

| 读取地址 | 字段 | 通过条件 |
|---|---|---|
| `0x08020000` | 初始主栈指针 MSP | 大于 `0x20000000`，不超过 `0x20020000`，且按 8 字节对齐 |
| `0x08020004` | 复位向量 | 最低位为 1，清除此位后的入口地址位于 `[0x08020298, 0x08100000)` |

栈向低地址增长，初始 MSP 可以指向 DTCM 上界。复位向量的最低位表示 Thumb 状态，检查地址时要去掉这一位，跳转时则保留它。下限中的 `0x298` 对应 CM7 向量表长度。若修改应用布局，需一起核对上述常量、[APP 链接脚本](../02_APP/Makefile/CM7/stm32h757xx_flash_CM7.ld)和 APP 的向量表偏移。

## 交出控制权

1. 检查通过后，CM7 输出 `[Bootloader] Vectors OK. Jumping to CM7 APP...` 并刷新 `stdout`。此时 SysTick 仍在运行，供 HAL 关闭 USART1 和复位时钟树时判断超时。
2. CM7 屏蔽中断，停止 SysTick，禁用并清除 NVIC 外部中断，再清除 SysTick 和 PendSV 的挂起状态。随后关闭已启用的缓存和 MPU。这里避免复位所有外设，以保留 CM4 等待唤醒所需的 HSEM 状态。
3. CM7 将 `SCB->VTOR` 设为 `0x08020000`，执行同步屏障，再用连续的 `msr msp`、`cpsie i` 和 `bx` 指令装入新栈指针、解除中断屏蔽并跳入应用的 `Reset_Handler`。成功后控制流不再返回。

## 构建与排查

在本目录执行 `make -C Makefile` 或运行 [Build All](.vscode/tasks.json)，输出位于 `Makefile/CM7/build/`。工程保留了 CM4 模板，实验只用 `02_APP` 生成的 CM4 固件。[调试配置](.vscode/launch.json)使用 J-Link 和 SWD，启动前请先构建，并核对本机 `serverpath` 和 `arm-none-eabi-gdb`。

向量无效时串口仍可用，程序输出 `[Bootloader] Invalid CM7 APP. Waiting for reset.`，随后循环执行 `__WFI()`。若关闭 USART1 或复位时钟失败，程序进入 `Error_Handler()`，此时可能没有后续日志。可在 `Bootloader_DeInit()` 内设置断点，检查两个 HAL 调用的返回值。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
