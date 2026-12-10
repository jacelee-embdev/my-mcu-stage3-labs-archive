[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 I2C4 BL24C16F EEPROM Read/Write Lab

## Overview

This lab uses I2C4 on the Cortex-M7 (CM7) to access a BL24C16F EEPROM. On each boot, the firmware writes four test bytes starting at `0x0000`, reads them back, and compares the result. USART1 reports the outcome. Cortex-M4 (CM4) synchronizes startup with CM7 through HSEM 0, completes HAL initialization, and enters an empty loop.

## Startup test and driver behavior

The [CM7 main program](CM7/Core/Src/main.c) initializes GPIO, USART1, and I2C4, then binds `hi2c4` to the EEPROM driver handle. The startup test runs in this order.

1. Call `BL24C16F_IsReady()` to check that the EEPROM acknowledges.
2. Write the hexadecimal bytes `11 22 33 44` starting at `0x0000` and wait for the EEPROM to finish its internal write cycle.
3. Read four bytes back from the same address and compare the buffers with `memcmp()`. The serial log reports if the device is unavailable, if either transfer fails, if the data differs, or if the comparison succeeds.
4. After the test, the main loop prints a status line about once per second. Each reset runs the write again and overwrites any data at `0x0000–0x0003`.

The [BL24C16F driver](BSP/BL24C16F/Src/bl24c16.c) divides the 2048-byte address space into eight 256-byte blocks. The upper three bits of the memory address select a block, corresponding to 7-bit I2C addresses `0x50–0x57`. The lower eight bits give HAL the address within the block. For example, memory address `0x0156` uses HAL device address `0xA2` and block offset `0x56`. The HAL address `0xA2` is the 7-bit address `0x51` shifted left by one bit.

The driver uses blocking `HAL_I2C_Mem_Read()` and `HAL_I2C_Mem_Write()` calls. It splits reads at 256-byte block boundaries and writes at 16-byte page boundaries. It polls for an ACK after writing each page. The startup test writes four bytes within a single page.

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
3. Verify that the BL24C16F is connected to [I2C4](CM7/Core/Src/i2c.c), with PD12 as SCL and PD13 as SDA. Both open-drain lines need bus pull-ups. Verify that the EEPROM is powered, shares ground, and permits writes through its write-protect configuration.
4. Open the serial terminal and reset the board. A successful test should produce the following lines, followed by `[CM7] System Running...` about once per second. The status line also continues after a failed test. Use the test messages to identify where the failure occurred.

```text
BL24C16F driver test start
EEPROM ready
EEPROM read/write OK
BL24C16F driver test done
```

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
