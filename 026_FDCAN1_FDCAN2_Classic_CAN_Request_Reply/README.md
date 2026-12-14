[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 Classic CAN Request and Reply with FDCAN1 and FDCAN2

## Objective

The two cores of one STM32H757XIH6 act as separate CAN nodes. The Cortex-M7 (CM7) sends a numbered request through FDCAN1 once per second. The Cortex-M4 (CM4) receives it through FDCAN2, validates the payload, and returns the same eight bytes under a different identifier. CM7 compares the reply with the outstanding request and prints `PASS` over USART1 when both fields match.

Both controllers run in normal mode and use **500 kbit/s Classic CAN data frames with standard identifiers**. Frames travel over an external bus. Even though the cores share a chip, the two CAN transceivers need to be on the same bus.

## Wiring and clock

| Core and peripheral | MCU TX | MCU RX | Role |
|---|---|---|---|
| [CM7 / FDCAN1](CM7/Core/Src/fdcan.c) | PB9 | PB8 | Send requests and receive replies |
| [CM4 / FDCAN2](CM4/Core/Src/fdcan.c) | PB6 | PB5 | Receive requests and send replies |
| [USART1 initialized by CM7](CM7/Core/Src/usart.c) | PA9 | PA10 | Log messages from both cores |

1. If the board has two CAN transceivers, use their bus terminals. For external transceivers, connect each controller's TX to its transceiver's TXD and RX to RXD. Keep the MCU pins separate from the CANH and CANL bus lines.
2. Connect CANH to CANH and CANL to CANL. Put both transceivers in normal operating mode and connect the grounds of non-isolated modules. Check termination at both ends of the bus before adding resistors, as the board may already provide them.
3. Connect PA9 to RX on a 3.3 V USB-to-serial adapter and connect their grounds. Leave PA10 disconnected for output only. Set the terminal to `115200 8N1` with hardware flow control off.

The [CM7 clock setup](CM7/Core/Src/main.c) enables HSE bypass. The [CubeMX project](STM32H757XIH6.ioc) selects a 25 MHz external clock for both FDCAN controllers. Check that the board supplies this clock. Both controllers use a prescaler of 2 and nominal time segments of 19 and 5 time quanta. The nominal bit rate is `25 MHz ÷ 2 ÷ (1 + 19 + 5) = 500 kbit/s`.

## One round trip

The [payload definition](Common/CAN/can_link.h) specifies two little-endian 32-bit unsigned integers. The first four bytes hold a sequence number and the next four hold its bitwise complement. The first request has sequence number 1, so both the request and its reply carry `01 00 00 00 FE FF FF FF`.

| Direction | Standard ID | Receiver action |
|---|---|---|
| CM7 → CM4 | `0x101` | [CM4](CM4/BSP/bsp_can.c) replies only if the second word is the bitwise complement of the first. |
| CM4 → CM7 | `0x102` | [CM7](CM7/BSP/bsp_can.c) checks that a reply is still pending and compares both words with the current request. |

Both images compile the [common CAN driver](Common/CAN/can_link.c). Each controller routes only the expected standard ID to receive FIFO0. The IT0 callback sets flags for new or lost messages. The main loop reads and validates frames, queues transmissions, and prints logs. Both cores use the [USART1 logger](Common/Debug/debug.c) from project 025, which uses HSEM 1 to keep log lines intact.

## Build and flash

Add GNU Make and the Arm GNU Toolchain to `PATH`. Run the following command from the project directory.

```sh
make -C Makefile
```

| Core | Output basename | Flash start address |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

Enable boot for both cores and program each image into its own Flash region. A `.hex` file includes addresses. For a `.bin` file, specify the start address in the table. In VS Code, the [debug configuration](.vscode/launch.json) runs [Build All](.vscode/tasks.json) and loads both `.elf` files over SWD using J-Link. Set `serverpath` to your local J-Link GDB Server executable and resume execution when CM7 stops at `main`.

## Verify communication

Open the serial terminal and reset the board. This example shows the expected output based on the firmware. The order of messages from the two cores may vary.

```text
[CM7] FDCAN1 ready, request every 1000 ms
[CM4] FDCAN2 ready, waiting for requests
[CM7] TX 0x101 seq=1 queued
[CM4] RX 0x101 seq=1 -> TX 0x102 queued
[CM7] RX 0x102 seq=1 PASS
```

`queued` confirms only that the controller accepted a frame into its transmit queue. Look for repeated `PASS` lines from CM7 with increasing sequence numbers to verify round trips.

- `TX timeout` means a transmission remained pending for 500 ms. The driver attempts to cancel it. Check both transceivers, the wiring, bus termination, and the bit rates.
- `Reply timeout` means CM7 did not confirm a matching reply within the 500 ms response window. Look for the same sequence number in the CM4 log to see whether the request arrived and the reply entered the queue.
- `Unexpected reply` means CM7 was no longer waiting for a reply or the payload did not match the current request.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
