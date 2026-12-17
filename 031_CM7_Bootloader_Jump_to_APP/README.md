[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 Bootloader Jump to the APP

After reset, CM7 runs the Bootloader, checks the application vectors in internal Flash, and branches to the CM7 APP reset handler. CM4 starts its own APP and enters STOP mode until the CM7 APP wakes it. A single USART1 terminal shows the vector check, application startup, and periodic messages from both cores.

## Build the three images

Add GNU Make and the Arm GNU Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, and `arm-none-eabi-size`) to `PATH`. Run both commands from this lab directory.

```sh
make -C 01_Bootloader/Makefile
make -C 02_APP/Makefile
```

The first command builds only the [CM7 Bootloader](01_Bootloader/README.md). The second builds the [CM4 and CM7 applications](02_APP/README.md). Each build directory contains `.elf`, `.hex`, and `.bin` files. **Both CM7 images have the same base name, `STM32H757XIH6_CM7`. Check the directory before selecting a file.**

| Image | Output path without extension | Flash start | Allocated space |
|---|---|---|---:|
| CM7 Bootloader | `01_Bootloader/Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` | 128 KiB |
| CM7 APP | `02_APP/Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08020000` | 896 KiB |
| CM4 APP | `02_APP/Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` | 1024 KiB |

In VS Code, open `01_Bootloader` and `02_APP` separately and run `Build All` in each. The default task at this level compiles the active file with the host GCC.

## Memory Map

The CM7 Bootloader and CM7 APP share Bank 1. The CM4 APP occupies Bank 2.

![STM32H757XIH6 memory map for the Bootloader and both applications](存储分布图.png)

[View full-size image](存储分布图.png) · [Download draw.io source](存储分布图.drawio)

## Program the board and check USART1

1. Enable dual-core boot with CM7 starting at `0x08000000` and CM4 at `0x08100000`. Program all three images over SWD. A `.hex` file carries its own addresses. For a `.bin` file, enter the address from the table. When programming separately, erase only the target region to preserve the images already written. Use only the CM4 image from `02_APP`.
2. Connect PA9 (USART1 TX) to RX on a 3.3 V USB-to-serial adapter and connect the grounds. PA10 can stay disconnected for logging. Set the terminal to 115200 baud, 8 data bits, no parity, 1 stop bit, and no flow control.
3. Open the terminal, reset the entire board, and let both cores run. With logging enabled, expect the first three lines below, followed by periodic messages from both cores. The last two lines can appear in either order.

```text
[Bootloader] Checking CM7 APP...
[Bootloader] Vectors OK. Jumping to CM7 APP...
[CM7] APP started.
[CM7] System Running...
[CM4] System Running...
```

CM7 waits 5 seconds after each periodic message and CM4 waits 10 seconds. Watch for at least 20 seconds to confirm that both prefixes recur.

## Locate a startup problem

- **`Invalid CM7 APP. Waiting for reset.`** means the [jump routine](01_Bootloader/CM7/Bootloader/bootloader.c) rejected the initial stack pointer or reset vector. Inspect the first two words at `0x08020000` and verify that the image is the CM7 APP. Reset after correcting the image. The Bootloader does not retry automatically.
- **If output stops at `Vectors OK.`**, only the entry checks have passed. They do not cover the entire image. Verify the CM7 APP contents, vector table offset, and CM4 boot state. Breakpoints at the CM7 APP’s `Reset_Handler` and `main` help distinguish a failed jump from a synchronization problem.
- **`[CM7] APP started.`** confirms that the CM7 APP has reinitialized USART1. Both cores then use HSEM 1 to serialize their messages. If only CM7 keeps printing, check which CM4 image was programmed and whether CM4 is running.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
