[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 Bootloader Vector Checks and Jump

This directory builds the first of the three images in the lab. CM7 starts at `0x08000000`, initializes the clocks, GPIO, and USART1 in [main.c](CM7/Core/Src/main.c), and calls `Bootloader_JumpToApp()`. The Bootloader leaves `DUAL_CORE_BOOT_SYNC_SEQUENCE` disabled so that the [CM7 APP](../02_APP/README.md) wakes CM4. See the [lab guide](../README.md) for the complete programming procedure.

## Check the application entry point

The [linker script](Makefile/CM7/stm32h757xx_flash_CM7.ld) limits the Bootloader to the first 128 KiB of Bank 1. [bootloader.h](CM7/Bootloader/bootloader.h) defines the adjacent application region and DTCM bounds. [Bootloader_CheckApp()](CM7/Bootloader/bootloader.c) checks two 32-bit words while USART1 is still available.

| Address | Field | Acceptance criteria |
|---|---|---|
| `0x08020000` | Initial main stack pointer (MSP) | Greater than `0x20000000`, at most `0x20020000`, and aligned to 8 bytes |
| `0x08020004` | Reset vector | Bit 0 is set and the address with that bit cleared lies in `[0x08020298, 0x08100000)` |

The stack grows downward, so the initial MSP may point to the upper boundary of DTCM. Bit 0 of the reset vector indicates Thumb state. The range check masks it out, and the branch uses the original value. The lower bound accounts for the `0x298` bytes of the CM7 vector table. If the layout changes, check these constants against the [APP linker script](../02_APP/Makefile/CM7/stm32h757xx_flash_CM7.ld) and the APP vector table offset.

## Transfer control

1. Once both checks pass, CM7 prints `[Bootloader] Vectors OK. Jumping to CM7 APP...` and flushes `stdout`. SysTick keeps running so HAL can measure timeouts while deinitializing USART1 and resetting the clock tree.
2. CM7 masks interrupts, stops SysTick, disables external interrupts in the NVIC, and clears pending external interrupts, SysTick, and PendSV. It then disables any active caches and the MPU. The code avoids a global peripheral reset to preserve the HSEM state that CM4 needs for wakeup.
3. CM7 sets `SCB->VTOR` to `0x08020000` and executes synchronization barriers. Three consecutive instructions, `msr msp`, `cpsie i`, and `bx`, load the new stack pointer, unmask interrupts, and branch to the APP’s `Reset_Handler`. A successful jump never returns.

## Build and troubleshoot

Run `make -C Makefile` or [Build All](.vscode/tasks.json) in this directory. Outputs go to `Makefile/CM7/build/`. The project retains a CM4 template. Use the CM4 image from `02_APP` for this lab. The [debug configuration](.vscode/launch.json) uses J-Link over SWD. Build first and check the local `serverpath` and availability of `arm-none-eabi-gdb`.

If either vector fails validation, the Bootloader prints `[Bootloader] Invalid CM7 APP. Waiting for reset.` and loops on `__WFI()`. If USART1 or clock deinitialization fails, execution enters `Error_Handler()` and further output may be unavailable. Set breakpoints inside `Bootloader_DeInit()` to inspect both HAL return values.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
