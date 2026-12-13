[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 W5500 TCP Echo Server over SPI1 Lab

## Objective

Send TCP data from a computer to the board and compare the reply with the original bytes. The Cortex-M7 (CM7) controls the W5500 over SPI1 and listens on Socket 0. The Cortex-M4 (CM4) synchronizes startup through HSEM 0, initializes the HAL, and enters an empty loop.

The repository includes a blank configuration template. Both cores build without local settings. In that case, CM7 reports the missing configuration and stops network initialization. Once you configure, rebuild, and flash the firmware, the server starts automatically on reset. Serial logs show diagnostic status and byte counts. The TCP client receives the original data, so use non-sensitive test content.

## Wiring

Connect the W5500 module as shown. Power it according to its specifications and connect the grounds. Connect the module and computer to the same lab network.

| STM32 pin | W5500 signal | Function |
|---|---|---|
| PA4 | CS | Software-controlled chip select, active low |
| PA5 | SCK | SPI1 clock |
| PA6 | MISO | Data from the module to CM7 |
| PA7 | MOSI | Data from CM7 to the module |
| PB7 | RST | Hardware reset, active low |

Connect USART1 TX (PA9) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. Leave PA10 unconnected if you only need the logs. Set the terminal to `115200 8N1` with hardware flow control off.

## Configure the network before building

In the lab directory, copy [Application/w5500_config.example.h](Application/w5500_config.example.h) to `Application/w5500_config.h`. Edit only the copy. Fill in the values after each `#define` and leave the tracked template blank.

| Macro | Value | Format |
|---|---|---|
| `W5500_BOARD_IP` | An unused static IPv4 address on the computer's subnet | Four decimal bytes |
| `W5500_NETMASK` | Lab network subnet mask | Four decimal bytes |
| `W5500_GATEWAY` | Lab network gateway address | Four decimal bytes |
| `W5500_MAC` | A unique unicast MAC address for the board on this LAN | Six bytes, using a `0x` prefix for hexadecimal values |
| `W5500_TCP_PORT` | Listening port for the TCP client | One decimal integer from 1 to 65535 |

Enter bytes in network order, separated by commas. Omit quotes, braces, and trailing semicolons. Decimal bytes range from 0 to 255 without leading zeros. The lab requires neither the computer's address nor a DNS server setting.

The [initialization code](Application/w5500_port.c) reads the settings at compile time. Rebuild and flash CM7 after any change. Git ignores the local header and build directories. Configured firmware contains network settings and should stay private. To produce a build without those settings, remove the local header, clear both cores' `build/` directories, and rebuild.

## Build and flash

Add GNU Make and the Arm GNU Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, and `arm-none-eabi-size`) to `PATH`. Run the following command from the lab directory or use [Build All](.vscode/tasks.json) in VS Code.

```sh
make -C Makefile
```

The [CM7 Makefile](Makefile/CM7/Makefile) builds the application, SPI1 driver, and bundled [WIZnet ioLibrary](Middlewares_User/ioLibrary_Driver/UPSTREAM.txt). To build a single core, run `make -C Makefile/CM7` or `make -C Makefile/CM4`. Each build produces `.elf`, `.hex`, and `.bin` files with the same basename.

| Core | Output basename | Flash start address |
|---|---|---|
| CM7 | `Makefile/CM7/build/STM32H757XIH6_CM7` | `0x08000000` |
| CM4 | `Makefile/CM4/build/STM32H757XIH6_CM4` | `0x08100000` |

Enable boot for both cores and program each image into its Flash region over SWD. Preserve the first region when programming the second. Open the serial terminal and reset the board.

## Verify the TCP echo

The [CM7 entry point](CM7/Core/Src/main.c) initializes GPIO, USART1, and SPI1 before calling `W5500Demo_Run()`. Check the serial log for version register value `0x04`, 2 KB each for the Socket 0 receive and transmit buffers, network register readback, and PHY link status.

When `TCP server listening` appears, connect a TCP client to the board address and port from your local header. Keep the connection open and send the ASCII text `hello` with automatic line endings disabled. Expect the same five bytes back. If the board receives and sends all five together, the serial log should look like this.

```text
Socket status: ESTABLISHED
Received 5 bytes, sent 5 bytes
```

The [echo loop](Application/w5500_demo.c) reads at most 256 bytes at a time and waits 10 ms after each iteration. Combine longer replies in order before comparing them. Use the serial counts to follow the transfer and check the actual content at the client.

## Troubleshooting

- **`Missing Application/w5500_config.h`** indicates that the local header was absent at build time. Check its path and filename, fill in all five fields, rebuild CM7, and flash it again.
- **The server is listening but the client cannot connect.** Check the Ethernet cable, PHY link, addresses, subnet masks, and client port selection.
- **The client cannot reconnect.** The demo tries to listen again after confirming `CLOSED`. It only logs `CLOSE_WAIT`. If the socket remains in that state, reset the board and retry.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
