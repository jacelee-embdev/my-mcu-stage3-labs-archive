[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 RTC Calendar UART Logging Lab

## Overview

This lab initializes the RTC calendar on the Cortex-M7 (CM7), reads the date, time and weekday, and logs them over USART1. The main loop calls `HAL_Delay(3000)` after each report. Cortex-M4 (CM4) synchronizes startup with CM7 through HSEM 0, completes HAL initialization, and enters an empty loop.

## RTC configuration and read sequence

The [RTC initialization code](CM7/Core/Src/rtc.c) uses 24-hour format and selects the internal low-speed oscillator (LSI) as the RTC clock source. It sets the asynchronous and synchronous prescaler registers to 127 and 255 respectively, for a total division factor of `(127 + 1) × (255 + 1) = 32768`. At the project's nominal 32 kHz LSI frequency, each RTC second takes about 1.024 seconds of elapsed time. The actual rate depends on the board's LSI frequency. The USART1 reporting interval is set by the HAL delay plus processing time.

1. After dual-core startup synchronization, CM7 initializes GPIO, USART1, and the RTC. On each boot, `MX_RTC_Init()` sets the calendar to `2026-12-09 22:00:00` and independently sets the weekday to `RTC_WEEKDAY_SATURDAY` (6). The calendar therefore starts from these preset values again after a reset.
2. The [CM7 main program](CM7/Core/Src/main.c) calls `HAL_RTC_GetTime()` followed by `HAL_RTC_GetDate()`, using `RTC_FORMAT_BCD` for both. Reading the time locks the calendar shadow registers. Reading the date next unlocks them and gives the program a consistent date and time pair.
3. `RTC_ReadDateTime()` converts the fields with `BCD2BIN`, for example from `0x26` to 26. The main loop prints a status line followed by `YYYY-MM-DD HH:MM:SS Weekday=n`, then waits 3000 ms.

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
3. Open the terminal and reset the board. Each report begins with `[CM7] System Running...` and then shows the RTC calendar. Expect the first calendar line to be close to `2026-12-09 22:00:00 Weekday=6`, with subsequent reports about three seconds apart. The weekday comes from the separately initialized RTC field. In this example, 6 represents Saturday, while December 9, 2026 falls on a Wednesday. Reset the board again to observe the calendar returning to the preset time.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
