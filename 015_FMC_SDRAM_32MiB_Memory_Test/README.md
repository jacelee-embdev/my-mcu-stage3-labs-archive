[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 FMC SDRAM 32 MiB Memory Test Lab

## Overview

This lab initializes external SDRAM on FMC Bank 2 and tests the 32 MiB range starting at `0xD0000000` on the Cortex-M7 (CM7). It checks the data bus, address aliasing, and data across the full range, then reports the result over USART1. Cortex-M4 (CM4) synchronizes startup with CM7 through HSEM 0 and then enters an empty loop.

## FMC initialization and memory test

The [CM7 main program](CM7/Core/Src/main.c) uses the MPU to make `0xD0000000–0xD1FFFFFF` read/write and non-cacheable. CM7 enables both instruction and data caches, while the test area retains its non-cacheable attributes. The test performs word accesses through a `volatile uint32_t` pointer.

The [FMC configuration](CM7/Core/Src/fmc.c) uses a 32-bit data bus, 12 row bits, nine column bits, four internal banks, and a CAS latency of two. FMC uses a 240 MHz D1HCLK source divided by three to produce a nominal 80 MHz SDRAM clock. The [SDRAM initialization](BSP/SDRAM/sdram.c) enables the clock, waits 1 ms, precharges all banks, issues eight auto-refresh cycles, and loads the mode register. It then programs the refresh count to 1230.

At startup, `SDRAM_Test()` runs three checks.

1. **Data bus.** Write each walking-one value and its complement to the base address and read back each write immediately.
2. **Address bus.** Write a pattern at the base address and at power-of-two word offsets. In turn, invert the pattern at one probe and check every probe to detect addresses that select the same memory location.
3. **Full range.** Generate data by XORing each word index with either `0xA5A5A5A5` or its complement. Each pass writes all 32 MiB before reading back and comparing every word.

The test overwrites the entire SDRAM range. On the first mismatch, it prints the phase, address, expected value, and actual value, then returns. If all checks pass, it prints `SDRAM test PASS (32 MiB)`. Once the test returns, the main loop prints a status line about once per second.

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

1. Confirm that booting is enabled for both cores, then use SWD to program each image into its Flash region. If you program the images separately, preserve the first region when programming the second.
2. Connect the board's USART1 TX (PA9) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. PA10 is USART1 RX and can be left unconnected when observing the log. Set the serial terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control.
3. Verify that the board's SDRAM wiring matches the 32-bit FMC Bank 2 configuration. The firmware uses the internal HSI and PLL for the system clock. Open the serial terminal and reset the board. Expect `SDRAM TEST` first. Wait for the full-range checks to finish and read the result line.

```text
SDRAM TEST
SDRAM test PASS (32 MiB)
[CM7] System Running...
```

If the log reports `SDRAM test FAIL`, use the phase and address to locate the first mismatch. The periodic status line only shows that the test returned and the main loop is running.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
