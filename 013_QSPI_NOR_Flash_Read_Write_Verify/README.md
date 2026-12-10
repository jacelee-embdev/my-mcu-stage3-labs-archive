[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 QSPI NOR Flash Read/Write Verification Lab

## Overview

This lab uses QUADSPI on the Cortex-M7 (CM7) to access external NOR flash. At startup, the firmware identifies the device, writes a test string near the end of a 32 MiB address space, and reads it back from the same address. USART1 reports the result of a byte-for-byte comparison. Cortex-M4 (CM4) synchronizes startup with CM7 through HSEM 0, completes HAL initialization, and enters an empty loop.

## Startup test and driver behavior

The [CM7 main program](CM7/Core/Src/main.c) initializes GPIO, USART1, and QUADSPI, then runs the following test once.

1. Call `norflash_init()` to read the JEDEC ID, enable quad data transfers, and configure addressing for the detected device. The serial log shows the IDs, detected device type, and address width. If initialization fails, the program logs an error and enters `Error_Handler()`.
2. Call `norflash_write()` to write `STM32H7 QSPI FLASH TEST` to external flash offset `0x01FFFF38`. The write spans 24 bytes including the terminating null. The offset is 200 bytes from the end of a 32 MiB address space. This test requires a compatible 256 Mbit device that supports four-byte addressing.
3. Call `norflash_read()` to read the same number of bytes, print the returned string, and compare all 24 bytes with `memcmp()`. After verification, the main loop prints a status line about once per second.

The [NOR flash driver](BSP/NORFLASH/Src/norflash.c) programs 256-byte pages. Before writing, it reads the containing 4 KiB sector into a buffer and checks the target bytes. If any target byte differs from `0xFF`, it erases the sector, merges the new data into the buffer, and writes the whole sector back. The startup test writes the test region on every boot and may erase and rewrite the final sector at `0x01FFF000`. Make sure this region is available for testing before running the firmware.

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
3. Verify that the external NOR flash is connected to [QUADSPI Bank 1](CM7/Core/Src/quadspi.c). PF10 is CLK, PG6 is NCS, and IO0 through IO3 use PF8, PF9, PF7, and PF6 respectively.
4. Open the serial terminal and reset the board. The identification line varies by device. A successful write and readback should produce the following lines, followed by `[CM7] System Running...` about once per second. The firmware logs `Write done.` when the write call returns. Use `Verify OK: read matches write.` to confirm that the test passed.

```text
Write addr: 0x01FFFF38, len: 24
Write data: STM32H7 QSPI FLASH TEST
Write done.
Read addr: 0x01FFFF38, len: 24
Read data:  STM32H7 QSPI FLASH TEST
Verify OK: read matches write.
```

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
