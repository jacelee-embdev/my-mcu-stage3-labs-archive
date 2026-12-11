[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 FatFs File and Directory Tests on SD NAND

## Objective

CM7 accesses SD NAND over SDMMC2 and runs nine FatFs tests once per boot. The suite mounts the volume, queries free space, checks file contents after writing, lists a directory, and attempts to remove the test files. USART1 reports each result and a final summary.

> **Use expendable storage only.** If the initial mount returns `FR_NO_FILESYSTEM`, the firmware automatically calls `f_mkfs()` to format the volume as FAT32 and retries the mount after a successful format. Even on a recognized volume, the tests can overwrite or delete existing files with the names below. Back up important data before powering the board.

## Interface and startup

The [CM7 application](CM7/Core/Src/main.c) configures a 480 MHz system clock using HSI and PLL1, then wakes CM4 through HSEM 0. CM7 initializes GPIO and USART1 and calls [`MX_FATFS_Init()`](CM7/FATFS/App/fatfs.c) to register the disk driver. Once registration succeeds, [`SDNAND_Init()`](BSP/SDNAND/sdnand.c) initializes the device. CM7 calls [`FATFS_RunAllTests()`](BSP/FATFS/bsp_fatfs_test.c) only after both steps succeed.

[SDMMC2](CM7/Core/Src/sdmmc.c) uses a four-bit data bus. FatFs accesses logical blocks through the [disk I/O layer](CM7/FATFS/Target/sd_diskio.c). The [FatFs configuration](CM7/FATFS/Target/ffconf.h) disables long filenames, so the suite uses short 8.3 names.

| Signal | CK | CMD | D0 | D1 | D2 | D3 |
|---|---|---|---|---|---|---|
| Pin | PD6 | PA0 | PB14 | PB15 | PB3 | PB4 |

## Test sequence and checks

| Serial label | Operation |
|---|---|
| `mount` | Mount immediately. Attempt formatting only when FatFs cannot recognize a file system. |
| `f_getfree` | Query free clusters and report total space, free space, and sectors per cluster. |
| `write/read` | Create or overwrite `TST01.TXT`, close and reopen it, then compare the text with the original line. |
| `append/sync` | Append a line and call `f_sync()`. |
| `f_printf` | Append formatted text containing the count 42 to the same file. |
| `seek/truncate` | Read `ABCD` at offset 10 in `TST02.TXT`, truncate to 10 bytes, and verify that `0123456789` remains. |
| `mkdir/readdir` | Create or reuse `TSTDIR`, write `TSTDIR/TST02.TXT`, and list the directory entries. |
| `stat/rename` | Report the size of `TST01.TXT` and rename it to `TST01.BAK`. |
| `unlink/cleanup` | Attempt to remove the renamed file, the nested file, the directory, and the root-level `TST02.TXT`. |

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
3. Open the terminal and reset the board. Follow the results after `FatFS Test Start`. A successful run should end with these lines.

```text
[PASS] stat/rename
[PASS] unlink/cleanup
======== FatFS Test ALL PASS ========
[CM7] System Running...
```

If the volume cannot be mounted, the suite prints `FatFS Test Abort` and skips the other eight tests. After a successful mount, a failed test prints `[FAIL]` and its FatFs result code. The suite continues and reports the failure count. Check the first failure before investigating later ones because several tests share a file.

The cleanup routine ignores the last three deletion results. Inspect the volume directly if you need to confirm that all test entries are gone. The main loop prints `System Running...` about once per second even after some failures.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
