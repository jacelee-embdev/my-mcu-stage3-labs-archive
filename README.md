**English** | [简体中文](README_zh.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# My MCU Stage 3 Labs Archive

An archive of projects from the third stage of my embedded systems learning, starting with STM32H7 development using STM32CubeMX and Makefiles.

## About This Archive

This repository preserves the projects and notes from my third stage of learning. I use it to document my progress, back up code, and revisit and reproduce experiments.

Projects are numbered in learning order and preserve the code, build configuration, and state of each experiment at the time. Each project is built independently. Refer to its documentation for hardware, toolchain, and instructions for running it.

## Project Index

Select a project name to open its English documentation.

| No. | Project | Description |
|---:|---|---|
| 001 | [STM32H757XIH6 CubeMX Base Project](001_STM32H757XIH6_CubeMX_Base/README.md) | Generates initialization code for CM7 and CM4 with STM32CubeMX and builds a separate firmware image for each core using Makefiles. |
| 002 | [STM32H757XIH6 Makefile UART Logging Lab](002_STM32H757XIH6_Makefile_UART_Log/README.md) | Builds both firmware images with Makefiles and runs CM7 at 480 MHz with `printf` redirected to USART1 for a status line about once per second. |
| 003 | [STM32H757XIH6 Button-Controlled LED Lab](003_Key_Control_LED/README.md) | Polls KEY0 on CM7, waits 25 ms after a high reading, toggles both LEDs, and logs over USART1. |
| 004 | [STM32H757XIH6 External Interrupt Lab](004_Key_EXTI_LED/README.md) | Toggles the blue LED on a KEY0 rising-edge interrupt and the green LED periodically in the CM7 main loop, with USART1 logs from both. |
| 005 | [STM32H757XIH6 UART Receive Interrupt Lab](005_UART_RX_Interrupt/README.md) | Receives USART1 bytes by interrupt and replies with their decimal values while the CM7 main loop sends a periodic count. |
| 006 | [STM32H757XIH6 MPU Read-Only Protection and MemManage Fault Lab](006_MPU_ReadOnly_Fault/README.md) | Makes a CM7 SRAM buffer read-only with the MPU, triggers a MemManage fault by attempting a write, and reports diagnostics over USART1. |
| 007 | [STM32H757XIH6 USART DMA Idle Reception and D-Cache Lab](007_USART_DMA_IDLE_Cache/README.md) | Receives USART1 commands with DMA and IDLE detection to control the blue LED and maintains the receive buffer when D-Cache is enabled. |
| 008 | [STM32H757XIH6 TIM1 Update Interrupt Lab](008_TIM1_Update_Interrupt/README.md) | Handles a TIM1 update interrupt every 50 ms on CM7 to toggle the green LED and log over USART1, while the main loop uses KEY0 to control the blue LED. |
| 009 | [STM32H757XIH6 ADC1 Voltage Measurement Lab](009_ADC1_Voltage_Measurement/README.md) | Takes one ADC1 reading on PA1 at CM7 startup, converts it to a voltage, and periodically reports the result over USART1. |
| 010 | [STM32H757XIH6 Independent Watchdog Timeout Reset Lab](010_IWDG_Timeout_Reset/README.md) | CM7 deliberately delays an IWDG1 refresh to trigger a watchdog reset and reports execution and restart over USART1. |
| 011 | [STM32H757XIH6 RTC Calendar UART Logging Lab](011_RTC_Calendar_UART_Logging/README.md) | CM7 initializes the RTC calendar, converts the BCD date, time, and weekday, and reports them over USART1 about every three seconds. |
| 012 | [STM32H757XIH6 I2C4 BL24C16F EEPROM Read/Write Lab](012_I2C4_BL24C16F_EEPROM_Read_Write/README.md) | At startup, CM7 writes four bytes to the BL24C16F EEPROM over I2C4, reads them back for comparison, and reports the result over USART1. |
| 013 | [STM32H757XIH6 QSPI NOR Flash Read/Write Verification Lab](013_QSPI_NOR_Flash_Read_Write_Verify/README.md) | CM7 identifies external NOR flash over QUADSPI, writes and reads back a test string near the end of a 32 MiB address space, and reports the result over USART1. |
| 014 | [STM32H757XIH6 CM7 STOP Mode and EXTI Button Wakeup Lab](014_CM7_STOP_EXTI_Button_Wakeup/README.md) | CM7 uses PA8 button interrupts to enter and wake from D1-domain STOP mode, then restores the system clock and USART1 logging. |
| 015 | [STM32H757XIH6 FMC SDRAM 32 MiB Memory Test Lab](015_FMC_SDRAM_32MiB_Memory_Test/README.md) | CM7 initializes SDRAM on FMC Bank 2, tests the data bus, address aliasing, and all 32 MiB, and reports the result over USART1. |
| 016 | [STM32H757XIH6 CM4-to-CM7 IPC with Shared Memory and HSEM](016_CM4_to_CM7_Shared_Memory_HSEM_IPC/README.md) | CM4 writes a message to shared memory about once per second and releases HSEM 1 to notify CM7, which checks the identifier and logs the sequence number and payload over USART1. |
| 017 | [STM32H757XIH6 SD NAND Last-Block Write and Readback Verification over SDMMC2](017_SDMMC2_SDNAND_Last_Block_Read_Write_Verify/README.md) | CM7 reads SD NAND capacity over SDMMC2, backs up the last logical block, writes and verifies a 512-byte pattern, then attempts to restore the backup. |
| 018 | [STM32H757XIH6 FatFs File and Directory Tests on SD NAND](018_SDNAND_FatFs_File_and_Directory_Tests/README.md) | CM7 accesses SD NAND over SDMMC2 and reports nine FatFs tests over USART1, including mounting, file readback, seeking, truncation, and directory listing. |
| 019 | [STM32H757XIH6 USB FS CDC Virtual COM Port Line Echo](019_USB_FS_CDC_Virtual_COM_Port_Line_Echo/README.md) | CM7 enumerates as a USB FS CDC virtual COM port and echoes each CRLF-terminated line with its payload length in bytes. |
| 020 | [STM32H757XIH6 USART1 Interrupt and Ring Buffer Echo Lab](020_USART1_Interrupt_Ring_Buffer_Echo/README.md) | CM7 receives bytes through USART1 interrupts, queues them in a ring buffer, and echoes them from the main loop. |
| 021 | [STM32H757XIH6 JSON Parsing, Serialization, and USART1 Output Lab](021_JSON_Parse_Serialize_USART1_Output/README.md) | CM7 parses a built-in JSON sample, validates field types, builds and serializes a new object, and sends it over USART1. |
| 022 | [STM32H757XIH6 CM7 DTCM Function Execution Lab](022_CM7_DTCM_Function_Execution/README.md) | CM7 copies .RamFunc from Flash to DTCM at startup, reports function addresses over USART1, and calls a DTCM function to toggle the PB1 LED. |
| 023 | [STM32H757XIH6 W5500 TCP Echo Server over SPI1 Lab](023_SPI1_W5500_TCP_Echo_Server/README.md) | CM7 controls the W5500 over SPI1, echoes TCP client data, and reports connection states and byte counts over USART1. |
| 024 | [STM32H757XIH6 RS-485 Send and Receive over USART6 and LPUART1](024_USART6_LPUART1_RS485_Send_Receive/README.md) | CM7 uses GPIOs to control the direction of two RS-485 ports, sends periodic test bytes over USART6 by default, and offers a bidirectional verification mode. |
| 025 | [STM32H757XIH6 Dual-Core USART1 Logging Template for CM7 and CM4](025_CM7_CM4_Shared_USART1_Logging/README.md) | CM7 initializes USART1, and both cores use HSEM 1 to send complete log lines over the same port, each prefixed with the core name. |
| 026 | [STM32H757XIH6 Classic CAN Request and Reply with FDCAN1 and FDCAN2](026_FDCAN1_FDCAN2_Classic_CAN_Request_Reply/README.md) | CM7 sends a request through FDCAN1 every second, CM4 validates and echoes the eight-byte payload through FDCAN2, and CM7 checks the reply and reports the result over USART1. |
| 027 | [STM32H757XIH6 RGB LCD Display Test with LTDC and DMA2D](027_LTDC_DMA2D_RGB_LCD_Display_Test/README.md) | CM7 drives an 800 × 480 RGB LCD through LTDC and uses DMA2D to fill a frame buffer in external SDRAM, cycling through solid colors, color bars, landscape and portrait grids, and text. |
| 028 | [STM32H757XIH6 Multi-Touch Drawing on an RGB LCD](028_RGB_LCD_Multi_Touch_Drawing/README.md) | CM7 polls a capacitive touch controller over software I²C and draws red strokes on an 800 × 480 RGB LCD as one or more fingers move across the screen. |
| 029 | [STM32H757XIH6 LVGL Touch Animations on an RGB LCD](029_LVGL_RGB_LCD_Touch_Animation/README.md) | CM7 runs LVGL 9.3.0 on an 800 × 480 RGB LCD and uses touch switches, mode buttons, and a speed slider to control a moving ball and a breathing-light effect. |
| 030 | [STM32H757XIH6 Internal Flash Erase, Write, and Readback Verification](030_Internal_Flash_Erase_Write_Read_Verify/README.md) | After startup checks pass, CM7 erases sector 7 of internal Flash Bank 1 (128 KiB), writes and verifies the first 32 bytes, and reports each word comparison over USART1. |
| 031 | [STM32H757XIH6 CM7 Bootloader Jump to the APP](031_CM7_Bootloader_Jump_to_APP/README.md) | The CM7 Bootloader checks the initial stack pointer and reset vector, then jumps to the CM7 APP, which wakes CM4 so both cores can log over USART1. |

## Usage

1. Clone or download this repository, then select a lab from the project index.
2. Read the project's documentation and check the MCU, hardware connections, and required toolchain.
3. Build the firmware as documented. For projects that use Makefiles, run the corresponding build commands from the project root. Projects with a `.vscode/` directory can use the configured build tasks and debug settings in VS Code.
4. Flash the firmware as documented, then check the serial output or other expected results. If a project includes multiple related firmware images, follow the documented build and flashing order.

Reproducible build outputs are excluded from version control. When using a project on its own, keep its source files, build and debug configuration, and applicable license files together.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the repository root for the full terms. Third-party components are subject to their respective licenses.
