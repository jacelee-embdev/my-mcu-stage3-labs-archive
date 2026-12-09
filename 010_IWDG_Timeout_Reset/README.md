[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 Independent Watchdog Timeout Reset Lab

## Overview

This lab demonstrates how the Cortex-M7 (CM7) on the STM32H757XIH6 uses the IWDG1 independent watchdog. The main loop first refreshes the counter before it expires, then deliberately lets it expire during a delay. USART1 logs the stages the program reaches and shows when it restarts after a watchdog timeout.

## Watchdog configuration and execution sequence

Cortex-M4 (CM4) synchronizes startup with CM7 through hardware semaphore HSEM 0, completes HAL initialization, and enters an empty loop. After waking CM4, CM7 initializes GPIO, USART1, and IWDG1. See [iwdg.c](CM7/Core/Src/iwdg.c) and the [CubeMX project](STM32H757XIH6.ioc) for the watchdog settings.

| Parameter | Setting |
|---|---|
| Clock | Internal low-speed oscillator (LSI), nominally 32 kHz |
| Prescaler | 64 |
| Reload value | 1500 |
| Window value | 4095, disabling the early-refresh restriction |

The nominal timeout after a refresh is about 3.0 seconds, calculated as `T = (1500 + 1) × 64 / 32000`. The actual timeout varies with the LSI frequency. The [CM7 main program](CM7/Core/Src/main.c) runs as follows.

1. After initializing IWDG1, it prints `Start`.
2. It prints `[CM7] System Running1...`, calls `HAL_IWDG_Refresh()`, and delays for 1000 ms.
3. It prints `[CM7] System Running2...`, refreshes again, and enters a 4000 ms delay.
4. The watchdog is expected to time out during this delay and trigger a reset. After startup, the serial output shows `Start` again.

## Build the firmware

Add GNU Make and the Arm GNU Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, and `arm-none-eabi-size`) to `PATH`. Run the following command from the lab directory to build the CM4 and CM7 firmware images.

```sh
make -C Makefile
```

To build a single core, run `make -C Makefile/CM4` or `make -C Makefile/CM7`. Each core's `build/` directory sits next to its Makefile and contains `.elf`, `.hex`, and `.bin` files with the same basename. Use the `.elf` file for debugging. A `.hex` file carries programming addresses. When programming a `.bin` file, enter the corresponding Flash start address in the programming tool.

| Core | Output basename | Flash start address |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

Open the lab directory in VS Code to use the `Build All`, `Build CM4`, or `Build CM7` tasks. The supplied Cortex-Debug launch configuration uses J-Link over SWD to debug CM7. Build the firmware first, set `serverpath` in [`launch.json`](.vscode/launch.json) to your local J-Link GDB Server executable, and make sure `arm-none-eabi-gdb` is available.

## Flash and observe the output

1. Confirm that the board supplies the 25 MHz external clock expected by the HSE bypass configuration and that booting is enabled for both cores. Use SWD to program each image into its Flash region. If you program the images separately, preserve the first region when programming the second.
2. Connect the board's USART1 TX (PA9) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. PA10 is USART1 RX and can be left unconnected when observing the log. Set the serial terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control.
3. Open the serial terminal, reset the board, and let the firmware run continuously. Expect a repeating sequence of `Start`, `[CM7] System Running1...`, and `[CM7] System Running2...`. The two running messages appear about a second apart. From the second running message to the next `Start`, expect roughly one watchdog timeout plus startup time. The `[CM7] System Running3...` line follows the 4000 ms delay, so it is absent when the watchdog resets the device as expected.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
