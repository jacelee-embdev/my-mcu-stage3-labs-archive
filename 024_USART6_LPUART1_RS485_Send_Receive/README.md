[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 RS-485 Send and Receive over USART6 and LPUART1

## Objective

Use USART6 and LPUART1 on the STM32H757XIH6 Cortex-M7 (CM7) to drive external RS-485 transceivers, with GPIOs selecting the direction. First observe the test byte sent periodically by USART6. With two MAX485 modules connected, let the ports take turns transmitting and verify the received bytes to see how half-duplex direction control works.

## How it works

After dual-core startup synchronization, the [CM7 entry point](CM7/Core/Src/main.c) initializes USART1, USART6, and LPUART1 and calls `RS485_Init()`. The Cortex-M4 (CM4) synchronizes startup through HSEM 0, initializes the HAL, and enters an empty loop.

The [RS-485 driver](BSP/RS485/rs485.c) starts with both direction pins low. To transmit, it drives the selected pin high and calls the blocking UART transmit function. On success, HAL waits for the last bit to leave the UART. When the call returns, the driver pulls the direction pin low, releases the bus, and restores receive mode. Reads keep the pin low and wait for a byte up to the requested timeout.

## Wiring

The direction pins are defined in [rs485_config.h](BSP/RS485/rs485_config.h). Connect UART TX to DI, RX to RO, and the direction GPIO to both DE and active-low `/RE`, sometimes labeled `RE`. Power each module according to its specifications and share a ground reference. Use modules or level conversion compatible with the MCU pin levels.

| Channel | TX → DI | RX ← RO | GPIO → DE and active-low RE |
|---|---|---|---|
| USART6 | PG14 | PG9 | PG12 |
| LPUART1 | PB6 | PB7 | PD4 |

Both RS-485 UARTs use `115200 8N1` with hardware flow control off. To read the logs, connect PA9 (USART1 TX) to RX on a 3.3 V USB-to-UART adapter and connect their grounds. Use `115200 8N1` for the log terminal as well.

## Build and flash

Add GNU Make and the Arm GNU Toolchain to `PATH`. From the lab directory, run the following command or use the [Build All](.vscode/tasks.json) task in VS Code.

```sh
make -C Makefile
```

| Core | Output basename | Flash start address |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

The build produces `.elf`, `.hex`, and `.bin` files. Enable boot for both cores and program both images over SWD. If programming them separately, preserve the Flash region already programmed. After switching modes, run `make -C Makefile/CM7` and reflash CM7. The [CM7 Makefile](Makefile/CM7/Makefile) compiles the RS-485 driver. The retained `rs485_uart_adapter.c` is for integration with a separate `uart_device.h` interface and is outside this lab's build.

## Default mode · Transmit with one module

1. Attach an RS-485 module to USART6. Connect a USB-to-RS-485 adapter to the bus and display incoming bytes in hexadecimal.
2. After reset, CM7 sends one `0x55` byte per loop and waits 10 ms after each attempt. The receiver should show a stream of `55` bytes. On PG12, expect a high pulse during transmission and a return to low afterward.
3. On a transmit error, USART1 prints `USART6 FAIL: TX error`. Successful sends have no per-byte log. Verify them at the RS-485 receiver.

## With two MAX485 modules · Bidirectional verification

Connect one module to USART6 and one to LPUART1. Wire the A and B lines by their module labels and connect the ground reference. In [CM7 main.c](CM7/Core/Src/main.c), change the `#if 0` on the `Two-module bidirectional test` line to `#if 1`. Change the `#if 1` on the `Single-module transmit test` line to `#if 0`. Enable only one of the two `RS485Test_Run()` implementations.

Rebuild and flash CM7. USART6 sends `0x55` for LPUART1 to receive, then LPUART1 sends `0xAA` for USART6 to receive. Each send or receive call uses a 20 ms timeout and the loop waits about one second after each round. Expect these results on the USART1 terminal.

```text
USART6 -> LPUART1 PASS: expected 0x55, received 0x55
LPUART1 -> USART6 PASS: expected 0xAA, received 0xAA
```

If you see `RX timeout or error` or a byte mismatch, check the UART settings, DI/RO wiring, and DE/RE connections on both modules. Then verify the A/B labels and ground connection.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
