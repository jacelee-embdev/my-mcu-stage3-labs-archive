[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 Dual-Core APP Startup and USART1 Logging

This directory builds the CM7 and CM4 applications. At reset, CM4 starts directly from Bank 2 while CM7 runs the [Bootloader](../01_Bootloader/README.md). The applications use hardware semaphores to synchronize startup and then share USART1 for logging. See the [lab guide](../README.md) for instructions on programming all three images.

## Vector tables and start addresses

| Core | Linker script | Flash start | Offset within the bank |
|---|---|---|---|
| CM7 | [896 KiB application region](Makefile/CM7/stm32h757xx_flash_CM7.ld) | `0x08020000` | `0x00020000` |
| CM4 | [1024 KiB application region](Makefile/CM4/stm32h757xx_flash_CM4.ld) | `0x08100000` | `0x00000000` |

The [system initialization code](Common/Src/system_stm32h7xx_dualcore_boot_cm4_cm7.c) enables `USER_VECT_TAB_ADDRESS`. On CM7, `SystemInit()` sets `SCB->VTOR` to the Bank 1 base plus `0x20000`, matching the address selected by the Bootloader before the jump. Check this offset after regenerating the project to prevent interrupts from using the Bootloader vector table.

## Startup sequence

1. [CM4](CM4/Core/Src/main.c) enables notifications for HSEM 0 and puts the D2 domain into STOP mode to wait for CM7.
2. [CM7](CM7/Core/Src/main.c) waits for D2 to stop, initializes HAL and the system clock, and takes HSEM 1. It then takes and releases HSEM 0 to wake CM4. A timeout while waiting for D2 to stop or resume leads to `Error_Handler()`.
3. After wakeup, CM4 initializes HAL and enables its own USART1 clock request. CM7 configures GPIO and [USART1](CM7/Core/Src/usart.c), prints `[CM7] APP started.` with `printf()` while holding HSEM 1, and releases the semaphore. CM4 can now print through the initialized port.

## Build and verify

Run `make -C Makefile` or [Build All](.vscode/tasks.json) in this directory. The images appear in `Makefile/CM4/build/` and `Makefile/CM7/build/`. The [debug configuration](.vscode/launch.json) builds and loads both applications and stops at CM7’s `main`. Check the J-Link GDB Server path and make sure the Bootloader is already present at the start of Bank 1.

Monitor USART1 at 115200 baud, 8N1, with flow control disabled. Each core runs on its own schedule, so the order of the messages can vary.

| Main loop message | Delay after each call |
|---|---:|
| `[CM7] System Running...` | 5000 ms |
| `[CM4] System Running...` | 10000 ms |

Both cores call [Debug_Printf()](Common/Debug/debug.c). It takes HSEM 1 before sending a record and waits for transmission to finish before releasing the semaphore. The timeout is 100 ms for the lock and 5 ms for each UART flag. To disable application logging, set `DEBUG_LOG_ENABLE` to `0U` in [debug.h](Common/Debug/debug.h), then rebuild and program both applications. The Bootloader messages remain enabled.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
