[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 SD NAND Last-Block Write and Readback Verification over SDMMC2

## Objective

CM7 uses SDMMC2 to report the capacity of an SD NAND device, inspect the first 16 bytes of block zero, and run a single 512-byte write and readback test on the last logical block. USART1 reports the comparison and the subsequent restore operation separately. The firmware accesses logical blocks directly without mounting a file system.

> **Every successful startup can overwrite the last block.** Use expendable storage. The backup exists only in RAM. A write or readback error returns before restoration, and a reset or power loss can also destroy the original data.

## Interface and startup

The [CM7 application](CM7/Core/Src/main.c) uses the internal 64 MHz HSI oscillator and PLL1 to set the system clock to 480 MHz. CM7 releases HSEM 0 to wake CM4, which completes startup synchronization and enters an empty loop. CM7 initializes GPIO and USART1 before calling `SDNAND_Init()`. Check the four-bit bus connections against the [SDMMC2 configuration](CM7/Core/Src/sdmmc.c).

| Signal | CK | CMD | D0 | D1 | D2 | D3 |
|---|---|---|---|---|---|---|
| Pin | PD6 | PA0 | PB14 | PB15 | PB3 | PB4 |

## Write and readback sequence

After successful initialization, CM7 calls [`SDNAND_Test()`](BSP/SDNAND/sdnand.c) once.

1. Print the logical block count, block size, and capacity. The firmware shifts the total byte count right by 20 bits, so the value labeled `MB` is in MiB. Read block zero and print its first 16 bytes in hexadecimal.
2. Check that the device has at least two logical blocks. Select `LogBlockNbr - 1` and back up its contents. If the backup read fails, skip the write.
3. Generate 512 bytes using `(i * 37U + 0x5AU) & 0xFFU`, write them, and read the same block back. After each blocking transfer, the driver waits for the card to return to `HAL_SD_CARD_TRANSFER`. The transfer and the wait each have a 1000 ms timeout.
4. Compare all 512 bytes with `memcmp()`. Both comparison outcomes lead to an attempt to write the backup back to the device. The firmware does not read the restored block again.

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

1. Confirm that booting is enabled for both cores. Use SWD to program each image into its Flash region. If you program the images separately, preserve the first region when programming the second.
2. Connect the board's USART1 TX (PA9) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. PA10 is USART1 RX and can be left unconnected when observing the log. Set the serial terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control.
3. Open the terminal and reset the board. Check that the reported `test sector` is one less than `LogBlockNbr`. After the capacity and block-zero output, a successful run should include these lines.

```text
SD NAND verify: write/read PASS
SD NAND verify: restore done
[CM7] System Running...
```

`write/read FAIL` indicates a mismatch. Even after a `PASS`, check separately for `restore failed`. The main loop prints `System Running...` about once per second. Some error paths also reach this loop.

If the log stops at `[CM7] SD NAND init start`, check the SDMMC2 connections and the return value of `HAL_SD_Init()`. A failure there enters `Error_Handler()` before the application can print `init failed`.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
