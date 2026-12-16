[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 Internal Flash Erase, Write, and Readback Verification

> **Back up the sector before running this lab.** On each boot, once the initial checks pass, CM7 erases all 128 KiB of Bank 1, sector 7 (`0x080E0000` through `0x080FFFFF`). It then writes only the first 32 bytes. Make sure the entire sector is available for the test. Check for configuration data, calibration values, and other firmware. A reset triggers another test.

## How the test works

[CM4](CM4/Core/Src/main.c) synchronizes with CM7 through hardware semaphore 0 (HSEM 0) at startup and then enters an empty loop. [CM7](CM7/Core/Src/main.c) initializes GPIO and USART1 and calls [`App_FlashWriteReadTest()`](CM7/Application/app.c) once before entering its main loop. USART1 reports the following steps in order.

1. **Check the address range.** The [CM7 linker script](Makefile/CM7/stm32h757xx_flash_CM7.ld) assigns the full 1024 KiB to Flash. If the load image ends beyond `0x080E0000` according to `__data_source_end`, or if bank swapping is active, the test returns before unlocking Flash. This check cannot detect user data stored separately in the sector.
2. **Erase and check.** CM7 unlocks Flash, calls `HAL_FLASHEx_Erase()` to erase one sector, and reads the first eight 32-bit words. All eight must read as `0xFFFFFFFF` before programming can begin. This check covers only the first 32 bytes.
3. **Program and lock.** CM7 calls `HAL_FLASH_Program()` with `FLASH_TYPEPROGRAM_FLASHWORD` to write one 256-bit Flash word in a single operation. Once the code attempts to unlock Flash, every exit path includes an attempt to lock it again.
4. **Compare each word.** After programming and locking succeed, CM7 reads the eight values at four-byte intervals and compares each with the corresponding test value. If D-Cache is enabled, the code invalidates the affected cache line before both the erase check and the final readback.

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

## Program the board and capture the output

1. Confirm that you can erase the test sector and that both cores are enabled at boot. Use SWD to program both images at the addresses in the table. When programming them separately, preserve the first image as you write the second.
2. Connect USART1 TX (PA9) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. You can leave PA10 disconnected when reading logs. Set the terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control.
3. Open the terminal before resetting the board. If the debugger stops at `main`, resume execution. A successful run should produce the following output.

```text
Flash test | Bank 1 | Sector 7 | 0x080E0000
Flash unlock OK
Flash erase OK, read=0xFFFFFFFF
Flash program OK
Flash lock OK
Address      Write       Read        Result
0x080E0000   12345678    12345678    PASS
0x080E0004   11223344    11223344    PASS
0x080E0008   55667788    55667788    PASS
0x080E000C   AABBCCDD    AABBCCDD    PASS
0x080E0010   87654321    87654321    PASS
0x080E0014   ABCDEF01    ABCDEF01    PASS
0x080E0018   13572468    13572468    PASS
0x080E001C   24681357    24681357    PASS
Flash Write Read Test PASS

[CM7] System Running...
```

## Interpret the results

Look for `Flash Write Read Test PASS` to confirm success. For a mismatch, find the row marked `FAIL` and compare the address, expected value, and actual value. If the test stops early, the first `FAIL:` message identifies the step that failed. A subsequent `Flash lock OK` confirms only that Flash was locked again.

Once the test function returns, the main loop prints `[CM7] System Running...` about once per second, even if the test failed. If this is the only line you see, you may have missed the startup output. Before resetting to capture it again, confirm that it is safe to erase the whole sector again.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
