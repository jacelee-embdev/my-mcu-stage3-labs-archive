[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 USART1 Interrupt and Ring Buffer Echo Lab

## Objective

CM7 receives bytes through USART1 interrupts, queues them in a ring buffer, and echoes them in order from the main loop. The lab demonstrates how an interrupt handler and the main loop share a buffer, including what happens when the buffer fills.

## Dual-core startup and serial settings

The [CM7 application](CM7/Core/Src/main.c) uses the internal 64 MHz HSI oscillator and PLL1 to obtain a 480 MHz system clock and a 240 MHz HCLK. CM7 wakes CM4 through HSEM 0, initializes GPIO, USART1, and the ring buffer, then starts the first single-byte interrupt receive. CM4 enters an empty loop after startup synchronization.

| USART1 signal | MCU pin | USB-to-serial adapter |
|---|---|---|
| TX | PA9 | RX |
| RX | PA10 | TX |
| GND | GND | GND |

[USART1](CM7/Core/Src/usart.c) uses **115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control**. Use an adapter with 3.3 V logic levels.

## Interrupt receive and echo

1. `HAL_UART_Receive_IT()` starts a single-byte receive. The [USART1 interrupt handler](CM7/Core/Src/stm32h7xx_it.c) passes control to the HAL. After a successful receive, `HAL_UART_RxCpltCallback()` adds the byte with `RingBuffer_PushByte()` and starts the next receive.
2. The [ring buffer](Middlewares_User/RING_BUFFER/ring_buffer.c) has 256 bytes of storage and reserves one slot to distinguish full from empty, giving it a usable capacity of 255 bytes. When full, pushing a new byte discards the oldest byte.
3. The main loop briefly masks the USART1 interrupt around `RingBuffer_PopByte()`. This protects the read index because the interrupt callback can also advance it when overwriting the oldest byte. The loop restores the previous interrupt state before calling the blocking `HAL_UART_Transmit()`. It continues polling while the buffer is empty.
4. On a UART error, the error callback restarts single-byte reception if the HAL has returned USART1 to the receive-ready state.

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

1. Confirm both cores can boot and program each image into its Flash region over SWD. Preserve the other image when programming the cores separately.
2. Cross-connect TX and RX as shown above and connect the grounds. Set the terminal to 115200 baud, 8N1, and no flow control. Disable local echo.
3. Reset the board and send `hello`. Expect the same five bytes in response. Each received byte is queued immediately, so you can turn off automatic line endings. If the terminal adds CR or LF, the firmware echoes those bytes as well.
4. Send several short messages to check echo order. If nothing comes back, check TX, RX, ground, both images, and whether CM7 has reached its main loop. Sustained input that outpaces the main loop can fill the buffer and cause older queued bytes to be dropped.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
