[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 Dual-Core USART1 Logging Template for CM7 and CM4

## Purpose

Use this project as a starting point for dual-core experiments. In project 002, only the Cortex-M7 (CM7) logs to USART1. The Cortex-M4 (CM4) enters an empty loop after startup synchronization. In this template, both cores call `Debug_Printf()` from their own main loops and write directly to the same USART1 peripheral. A single serial terminal shows whether both cores have reached their main loops. Each line starts with the name of the core that sent it.

| Core | Default output | Delay after each call |
|---|---|---|
| [CM7](CM7/Core/Src/main.c) | `[CM7] System Running...` | 1000 ms |
| [CM4](CM4/Core/Src/main.c) | `[CM4] System Running...` | 500 ms |

## How the cores share USART1

The template uses two hardware semaphores. Keep both IDs reserved when adding application code.

1. **HSEM 0 synchronizes startup.** CM4 enables notifications for HSEM 0 and puts the D2 domain in Stop mode. CM7 waits for this state, initializes the HAL and system clock, and takes HSEM 1. It then takes and releases HSEM 0 to wake CM4.
2. **HSEM 1 protects USART1 during initialization.** After waking, CM4 initializes the HAL and requests the USART1 clock with `__HAL_RCC_C2_USART1_CLK_ENABLE()`. Only CM7 configures the GPIO pins and [USART1](CM7/Core/Src/usart.c). CM7 releases HSEM 1 after `MX_USART1_UART_Init()` finishes, so CM4 cannot write a log record before the port is ready.
3. **HSEM 1 also protects each log record.** Both firmware images compile the same [debug.c](Common/Debug/debug.c). Once `Debug_Printf()` takes HSEM 1, it calls `vprintf()`. Each core's `_write()` calls `__io_putchar()` to write one byte at a time to `USART1->TDR`. The sender flushes `stdout` and waits for the transmission complete flag (`TC`) before releasing the semaphore. This keeps the characters of two records from interleaving when both cores log at once.

## Build and flash

Add GNU Make and the Arm GNU Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, and `arm-none-eabi-size`) to `PATH`. Run the following command from the project directory to build both firmware images.

```sh
make -C Makefile
```

| Core | Output basename | Flash start address |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

Enable boot for both cores and use SWD to program each image into its Flash region. A `.hex` file carries its own addresses. For a `.bin` file, specify the start address in the table. If programming the images separately, preserve the first image when writing the second.

In VS Code, open the project directory to use the [build tasks](.vscode/tasks.json) for `Build All`, `Build CM4`, or `Build CM7`. The [Cortex-Debug launch configuration](.vscode/launch.json) runs `Build All`, loads both `.elf` files over SWD using J-Link, and stops at `main` on CM7. Set `serverpath` to your J-Link GDB Server executable and make sure `arm-none-eabi-gdb` is available.

## Check the serial output

Connect PA9 (USART1 TX) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. PA10 (USART1 RX) can stay disconnected for logging. Set the terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control. Open the terminal and reset the board. When debugging, resume execution from `main`.

Expect about one line per second from CM7 and two from CM4. Each core times its own loop, so either core may print first and the order can vary. Check that both prefixes keep appearing and each line is complete.

## Reuse the template

Copy the entire project. Keep the startup synchronization code on both cores and the `Common/Debug` source and include paths in the [CM7 Makefile](Makefile/CM7/Makefile) and [CM4 Makefile](Makefile/CM4/Makefile). Replace the sample messages with application logs. For example, the CM4 loop can print a counter.

```c
static unsigned long count = 0;
Debug_Printf("[CM4] count=%lu\r\n", count++);
HAL_Delay(500U);
```

- Send each record in one call, including the core name and `\r\n`. A direct `printf()` bypasses the lock. Splitting one record across several calls to `Debug_Printf()` lets the other core print between calls.
- Call the function from the main loop with interrupts unmasked and the HAL tick running. The timeout is 100 ms for acquiring HSEM 1 and 5 ms for each USART flag wait. The function returns the character count on success or `-1` on failure. A timeout during transmission can leave a partial line.
- To disable logging on both cores, set `DEBUG_LOG_ENABLE` to `0U` in [debug.h](Common/Debug/debug.h), then rebuild and flash both images. With logging disabled, `Debug_Printf()` returns `0`.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
