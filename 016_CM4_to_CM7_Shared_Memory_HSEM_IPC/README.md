[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM4-to-CM7 IPC with Shared Memory and HSEM

## Overview

Cortex-M4 (CM4) writes a message to shared memory about once per second and releases a hardware semaphore to notify Cortex-M7 (CM7). CM7 checks the message identifier and prints the sequence number and payload over USART1. Both cores use the same 12-byte message slot starting at `0x38001000`.

## Dual-core startup and message transfer

1. **Startup synchronization.** CM4 enables HSEM 0 release notifications and enters D2-domain STOP mode. After configuring the system clock, CM7 takes and releases HSEM 0 to wake CM4. CM7 then initializes GPIO and USART1 and enables HSEM 1 release notifications and the `HSEM1_IRQn` interrupt.
2. **Sending.** The [CM4 main loop](CM4/Core/Src/main.c) calls `HAL_HSEM_FastTake(1)`. On success it increments the sequence number, writes the fields below in order, executes the `__DMB()` memory barrier, and releases HSEM 1. If the semaphore is unavailable, CM4 skips that write. Each iteration ends with a 1000 ms delay.
3. **Receiving.** The [interrupt handler](CM7/Core/Src/stm32h7xx_it.c) calls `HAL_HSEM_IRQHandler()`. The release callback re-enables notifications and sets a pending flag. The [CM7 main loop](CM7/Core/Src/main.c) clears the flag, executes `__DMB()`, copies the three fields into a local structure, and checks the identifier.

| Field | Type | Content |
|---|---|---|
| `magic` | `uint32_t` | Fixed identifier `0x434D344D` |
| `sequence` | `uint32_t` | Starts at 1 on the first successful send and increments with each subsequent send |
| `payload` | `uint32_t` | `1000 + sequence` |

The slot holds only the latest message. CM7 reads without acquiring the semaphore, and the protocol has no per-message acknowledgment. If a debugger pauses CM7 while CM4 keeps running, newer data can overwrite an unread message and cause a gap in the printed sequence.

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

Open the lab directory in VS Code to use the `Build All`, `Build CM4`, or `Build CM7` tasks. The supplied Cortex-Debug launch configuration uses J-Link over SWD to debug CM7. The launch configuration runs `Build All` and loads both ELF images. Set `serverpath` in [`launch.json`](.vscode/launch.json) to your local J-Link GDB Server executable, and make sure `arm-none-eabi-gdb` is available.

## Flash and observe the output

1. Confirm that the board supplies the 25 MHz external clock expected by the HSE bypass configuration and that booting is enabled for both cores. Use SWD to program each image into its Flash region. If you program the images separately, preserve the first region when programming the second.
2. Connect the board's USART1 TX (PA9) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. PA10 is USART1 RX and can be left unconnected when observing the log. Set the serial terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control.
3. Open the terminal and reset the board. If the debugger stops at CM7's `main`, resume execution. This example starts at sequence 2. Which message appears first depends on the startup timing of the two cores.

```text
CM7 ready, waiting CM4 message
CM7 recv <- CM4: seq=2 payload=1002
CM7 recv <- CM4: seq=3 payload=1003
```

Check that subsequent messages arrive about once per second and that each payload equals the sequence number plus 1000. If the log shows `CM7 recv invalid magic`, compare the shared address, packet layout, and identifier used by the two cores.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
