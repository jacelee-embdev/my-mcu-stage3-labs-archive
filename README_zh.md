**简体中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# MCU 嵌入式学习第三阶段工程归档

本仓库用于归档我在嵌入式学习第三阶段的工程，从使用 STM32CubeMX 和 Makefile 开发 STM32H7 开始。

## 归档说明

本仓库保存第三阶段积累的工程和笔记，用于记录学习过程、备份代码，以及回顾和复现实验。

工程按学习顺序编号，保留当时的代码、构建配置和实验状态。各工程独立构建，具体硬件、工具链和运行方法以各工程的说明为准。

## 工程索引

单击工程名称可查看对应的中文说明。

| 编号 | 工程 | 实现内容 |
|---:|---|---|
| 001 | [STM32H757XIH6 CubeMX 基础工程](001_STM32H757XIH6_CubeMX_Base/README_zh.md) | 使用 STM32CubeMX 生成 CM7 和 CM4 的初始化代码，并通过 Makefile 分别构建两份固件。 |
| 002 | [STM32H757XIH6 Makefile 串口日志实验](002_STM32H757XIH6_Makefile_UART_Log/README_zh.md) | 通过 Makefile 构建双核固件，CM7 以 480 MHz 运行，将 `printf` 重定向到 USART1，约每秒输出一行运行日志。 |
| 003 | [STM32H757XIH6 按键控制 LED 实验](003_Key_Control_LED/README_zh.md) | 在 CM7 上轮询 KEY0，检测到高电平后延时 25 ms，翻转两个 LED 并通过 USART1 输出日志。 |
| 004 | [STM32H757XIH6 外部中断实验](004_Key_EXTI_LED/README_zh.md) | CM7 通过 KEY0 上升沿中断翻转蓝灯，主循环定时翻转绿灯，两处均通过 USART1 输出日志。 |
| 005 | [STM32H757XIH6 串口接收中断实验](005_UART_RX_Interrupt/README_zh.md) | CM7 通过 USART1 逐字节中断接收并回显十进制字节值，同时在主循环定时发送计数。 |
| 006 | [STM32H757XIH6 MPU 只读保护与 MemManage 异常实验](006_MPU_ReadOnly_Fault/README_zh.md) | CM7 用 MPU 保护 SRAM 缓冲区，在尝试写入只读区域时触发 MemManage 异常，并通过 USART1 输出诊断信息。 |
| 007 | [STM32H757XIH6 USART DMA 空闲接收与 D-Cache 实验](007_USART_DMA_IDLE_Cache/README_zh.md) | CM7 通过 USART1 DMA 和 IDLE 事件接收串口命令控制蓝灯，并在 D-Cache 启用时维护接收缓冲区。 |
| 008 | [STM32H757XIH6 TIM1 更新中断实验](008_TIM1_Update_Interrupt/README_zh.md) | CM7 每 50 ms 响应一次 TIM1 更新中断，翻转绿灯并通过 USART1 输出日志，主循环通过 KEY0 控制蓝灯。 |
| 009 | [STM32H757XIH6 ADC1 电压测量实验](009_ADC1_Voltage_Measurement/README_zh.md) | CM7 启动时通过 ADC1 对 PA1 进行一次转换，将结果换算为电压并通过 USART1 定时输出。 |
| 010 | [STM32H757XIH6 独立看门狗超时复位实验](010_IWDG_Timeout_Reset/README_zh.md) | CM7 故意延迟刷新 IWDG1 以触发超时复位，并通过 USART1 输出运行和重启日志。 |
| 011 | [STM32H757XIH6 RTC 日历与串口输出实验](011_RTC_Calendar_UART_Logging/README_zh.md) | CM7 初始化 RTC 日历，读取并转换 BCD 日期、时间和星期，约每 3 秒通过 USART1 输出。 |
| 012 | [STM32H757XIH6 I2C4 BL24C16F EEPROM 读写实验](012_I2C4_BL24C16F_EEPROM_Read_Write/README_zh.md) | CM7 启动时通过 I2C4 向 BL24C16F EEPROM 写入四个字节，读回比对并通过 USART1 报告结果。 |
| 013 | [STM32H757XIH6 QSPI NOR Flash 读写校验实验](013_QSPI_NOR_Flash_Read_Write_Verify/README_zh.md) | CM7 通过 QUADSPI 识别外部 NOR Flash，在 32 MiB 地址空间末端附近写入并读回测试字符串，通过 USART1 输出校验结果。 |
| 014 | [STM32H757XIH6 CM7 STOP 模式与 EXTI 按键唤醒实验](014_CM7_STOP_EXTI_Button_Wakeup/README_zh.md) | CM7 通过 PA8 按键中断进入和退出 D1 域 STOP，唤醒后恢复系统时钟和 USART1 日志。 |
| 015 | [STM32H757XIH6 FMC SDRAM 32 MiB 内存测试实验](015_FMC_SDRAM_32MiB_Memory_Test/README_zh.md) | CM7 初始化 FMC Bank 2 的 SDRAM，依次检查数据线、地址混叠和全 32 MiB 读写，并通过 USART1 报告结果。 |
| 016 | [STM32H757XIH6 CM4 到 CM7 的共享内存与 HSEM 通信实验](016_CM4_to_CM7_Shared_Memory_HSEM_IPC/README_zh.md) | CM4 约每秒写入一条共享内存消息并释放 HSEM 1，CM7 收到通知后校验标识，通过 USART1 输出序号和载荷。 |
| 017 | [STM32H757XIH6 SDMMC2 接口 SD NAND 末块读写校验实验](017_SDMMC2_SDNAND_Last_Block_Read_Write_Verify/README_zh.md) | CM7 通过 SDMMC2 读取 SD NAND 容量，备份末个逻辑块，写入并回读校验 512 字节测试数据，随后尝试写回备份。 |
| 018 | [STM32H757XIH6 SD NAND 上的 FatFs 文件与目录操作实验](018_SDNAND_FatFs_File_and_Directory_Tests/README_zh.md) | CM7 通过 SDMMC2 访问 SD NAND，运行 FatFs 卷挂载、文件读写、定位截断和目录遍历等九项测试，通过 USART1 报告结果。 |
| 019 | [STM32H757XIH6 USB FS CDC 虚拟串口行回显实验](019_USB_FS_CDC_Virtual_COM_Port_Line_Echo/README_zh.md) | CM7 枚举为 USB FS CDC 虚拟串口，接收以 CRLF 结尾的文本并回显原始数据和字节数。 |
| 020 | [STM32H757XIH6 USART1 中断接收与环形缓冲区回显实验](020_USART1_Interrupt_Ring_Buffer_Echo/README_zh.md) | CM7 通过 USART1 中断逐字节接收，用环形缓冲区暂存，并在主循环中回显。 |
| 021 | [STM32H757XIH6 JSON 解析、序列化与 USART1 输出实验](021_JSON_Parse_Serialize_USART1_Output/README_zh.md) | CM7 解析内置 JSON 样例，校验字段类型，构造并序列化新对象，通过 USART1 输出结果。 |
| 022 | [STM32H757XIH6 CM7 DTCM 函数执行实验](022_CM7_DTCM_Function_Execution/README_zh.md) | CM7 启动时将 Flash 中的 .RamFunc 复制到 DTCM，通过 USART1 对比函数地址，并调用 DTCM 中的函数翻转 PB1 LED。 |
| 023 | [STM32H757XIH6 SPI1 驱动 W5500 实现 TCP 回显服务器实验](023_SPI1_W5500_TCP_Echo_Server/README_zh.md) | CM7 通过 SPI1 驱动 W5500，回显 TCP 客户端数据，通过 USART1 输出连接状态和收发字节数。 |
| 024 | [STM32H757XIH6 USART6 与 LPUART1 的 RS-485 收发实验](024_USART6_LPUART1_RS485_Send_Receive/README_zh.md) | CM7 用 GPIO 切换两路 RS-485 的收发方向，默认由 USART6 周期发送测试字节，可切换到两路双向收发校验。 |
| 025 | [STM32H757XIH6 CM7 与 CM4 共用 USART1 日志模板](025_CM7_CM4_Shared_USART1_Logging/README_zh.md) | CM7 初始化 USART1，CM7 和 CM4 通过 HSEM 1 互斥访问同一串口，分别输出带核名的完整日志行。 |
| 026 | [STM32H757XIH6 FDCAN1 与 FDCAN2 经典 CAN 请求应答实验](026_FDCAN1_FDCAN2_Classic_CAN_Request_Reply/README_zh.md) | CM7 通过 FDCAN1 每秒发送一次请求，CM4 通过 FDCAN2 校验并原样回传 8 字节载荷，CM7 比对应答后通过 USART1 输出结果。 |
| 027 | [STM32H757XIH6 LTDC 与 DMA2D 驱动 RGB 液晶屏显示测试](027_LTDC_DMA2D_RGB_LCD_Display_Test/README_zh.md) | CM7 使用 LTDC 驱动 800 × 480 的 RGB 液晶屏，通过 DMA2D 填充外部 SDRAM 中的帧缓冲区，循环显示纯色、彩条、横竖屏网格和文字。 |
| 028 | [STM32H757XIH6 RGB 液晶屏多点触摸画板实验](028_RGB_LCD_Multi_Touch_Drawing/README_zh.md) | CM7 通过软件 I²C 轮询电容触摸控制器，在 800 × 480 的 RGB 液晶屏上用红线绘制单指或多指滑动轨迹。 |
| 029 | [STM32H757XIH6 LVGL RGB 液晶屏触摸动效实验](029_LVGL_RGB_LCD_Touch_Animation/README_zh.md) | CM7 在 800 × 480 的 RGB 液晶屏上运行 LVGL 9.3.0，用触摸开关、模式按钮和速度滑块控制轨迹小球与呼吸灯。 |
| 030 | [STM32H757XIH6 片内 Flash 擦除、写入与读回校验实验](030_Internal_Flash_Erase_Write_Read_Verify/README_zh.md) | CM7 每次启动通过检查后擦除片内 Flash Bank 1 的第 7 扇区（128 KiB），写入并读回校验前 32 字节，通过 USART1 输出逐字比对结果。 |
| 031 | [STM32H757XIH6 CM7 Bootloader 跳转到 APP 实验](031_CM7_Bootloader_Jump_to_APP/README_zh.md) | CM7 Bootloader 检查应用的初始栈指针和复位向量后跳转到 CM7 APP，后者唤醒 CM4，双核通过 USART1 输出运行日志。 |

## 使用说明

1. 克隆或下载本仓库，从工程索引选择实验。
2. 阅读工程说明，核对 MCU、硬件连接和所需工具链。
3. 按工程说明构建固件。使用 Makefile 的工程可以在工程根目录执行相应的构建命令。提供 `.vscode/` 配置的工程可以在 VS Code 中使用配置好的构建任务和调试设置。
4. 按工程说明烧录固件，检查串口输出或其他预期现象。包含多个配套固件的工程按说明中的顺序构建和烧录。

可重新生成的编译产物不纳入版本管理。单独使用某个工程时，请一并保留源码、构建和调试配置，以及适用的许可证文件。

## 许可证

本项目采用 **MIT License** 开源许可证。Copyright (c) 2026 JesMicro。完整条款请参阅根目录的 [LICENSE](LICENSE) 文件。第三方组件遵循各自的许可证。
