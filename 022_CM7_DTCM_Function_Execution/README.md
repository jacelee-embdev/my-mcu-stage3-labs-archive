[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 DTCM Function Execution Lab

## Objective

Place two CM7 demo functions in the `.RamFunc` section. Program the firmware into Flash and copy that section into DTCM during reset. Compare the entry addresses of a regular function and the RAM functions over USART1, then observe the LED on PB1 to see how the load and execution addresses are used.

## Linking and startup

The [CM7 Flash linker script](Makefile/CM7/stm32h757xx_flash_CM7.ld) uses `>RAM AT> FLASH` for `.RamFunc`. Here `RAM` is the 128 KiB DTCM region at `0x20000000` through `0x2001FFFF`.

| Linker symbol | Meaning |
|---|---|
| `_siramfunc` | Start of the section's load image in Flash |
| `_sramfunc` | Start of the section's execution range in DTCM |
| `_eramfunc` | End of the section's execution range in DTCM |

The [CM7 startup assembly](Makefile/CM7/startup_stm32h757xx_CM7.s) copies the section from Flash into DTCM before calling `main()`. The [CM7 main program](CM7/Core/Src/main.c) then completes dual-core startup synchronization and initializes GPIO and USART1.

## Address checks and LED output

The [application](Application/ram.c) prints the entry address of the regular `RAM_GetFlashSelfAddress()` function and the two functions marked with `__RAM_FUNC`. It checks whether each address falls within DTCM. The startup `OK` line reports the result of this address check. The main loop performs the LED toggle afterward.

The main loop calls `RAM_RunLoopTask()`, which invokes `RAM_ToggleLed()` in DTCM, and waits 500 ms. The `HAL_GPIO_TogglePin()` routine it calls remains in the regular Flash text section.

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
3. Open the terminal before resetting the board. Exact addresses vary by build. Expect addresses in the following ranges.

```text
===== RAM Execute Demo =====
Flash function addr : 0x08...... [Flash]
RAM function addr   : 0x200..... [RAM]
RAM_ToggleLed addr  : 0x200..... [RAM]
```

The LED on PB1 should change state about every 500 ms. If the log reports `.RamFunc not in RAM`, use `arm-none-eabi-objdump -h Makefile/CM7/build/STM32H757XIH6_CM7.elf` to inspect the section's execution address (VMA) and load address (LMA). Also check the programmed CM7 image and the startup copy code.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
