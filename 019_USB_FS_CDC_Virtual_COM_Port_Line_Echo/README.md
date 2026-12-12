[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 USB FS CDC Virtual COM Port Line Echo

## Objective

CM7 enumerates the board as a CDC virtual COM port over USB OTG FS. When the host sends a line ending in CRLF, the device returns the payload length in bytes and echoes the original bytes. USART1 emits a separate heartbeat about once per second for startup diagnostics.

## Interfaces and startup

| Interface | Pins | Function |
|---|---|---|
| USB OTG FS | PA12 (D+), PA11 (D−) | Full-speed CDC device using the internal PHY |
| USART1 | PA9 (TX), PA10 (RX) | Separate logs at 115200 baud |

The [CM7 application](CM7/Core/Src/main.c) uses HSEM 0 for dual-core startup synchronization. CM7 initializes the USB device stack, the CDC interface, and USART1. The [USB clock configuration](CM7/USB_DEVICE/Target/usbd_conf.c) selects PLL1 Q. A 25 MHz external clock on the HSE bypass input gives a 240 MHz system clock and a 48 MHz USB clock with the supplied PLL1 settings.

## Receive and echo sequence

1. The [USB device layer](CM7/USB_DEVICE/App/usb_device.c) registers the CDC class and starts the device. When the host has configured the device and the CDC IN endpoint is idle, the main loop sends the `STM32H757 USB VCP Ready` banner and input prompt once.
2. The [CDC receive callback](CM7/USB_DEVICE/App/usbd_cdc_if.c) passes incoming bytes to the [USB VCP parser](BSP/USB/usb_vcp.c). The parser marks a line complete only after consecutive `\r\n` bytes, including when the two bytes arrive in separate USB packets.
3. The CM7 application polls about every 10 ms. When it can transmit and has a complete line, it reads the payload with `USBVCP_GetLine()` and sends `RX LEN: <byte count>` followed by the original payload over the same virtual COM port. The count excludes CRLF and measures bytes even for multibyte text.

The parser holds one complete line and ignores additional bytes until the main loop consumes it. Send at most 198 payload bytes per line and wait for each reply before sending the next line.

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

1. Confirm that both cores can boot and program each image into its Flash region over SWD. Preserve the first image when programming the second one.
2. Connect the board's PA11/PA12 USB port to the host with a data-capable cable. Open the new virtual COM port, disable local echo, and set the terminal to send **CRLF**. Try sending a line even if you miss the startup prompt, which may have been sent before you opened the terminal.
3. Send `hello` followed by CRLF. Expect the following output. Sending LF or CR alone does not complete the line.

```text
RX LEN: 5
hello
```

For separate startup diagnostics, connect PA9 to RX on a 3.3 V USB-to-serial adapter and connect their grounds. Set this terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no flow control. Expect `[CM7] System Running...` about once per second. If the heartbeat appears but the device does not enumerate, check the target USB port, the data cable, and the HSE clock input.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
