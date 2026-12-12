[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 JSON Parsing, Serialization, and USART1 Output Lab

## Objective

On CM7, parse a built-in JSON sample and validate its string, number, and Boolean fields. Build a new object, serialize it as compact JSON, and inspect the values and types in the USART1 output. The temperature is a constant in the firmware sample.

## Program flow

The [CM7 application](CM7/Core/Src/main.c) uses HSI and PLL1 to configure a 480 MHz system clock and synchronizes startup with CM4 through HSEM 0. After initializing GPIO and USART1, it calls [`App_RunJsonDemo()`](Application/app.c) once.

1. Use [`cjson_parse()`](Middlewares_User/cjson/cjson.c) to parse `{"device":"STM32H7","temp":36.5,"online":true}`. Retrieve `device`, `temp`, and `online`, and check that they are a string, a number, and a Boolean, respectively.
2. Build an output object with `status` set to `"ok"`. Copy the parsed values to `echo_device`, `echo_temp`, and `echo_online`, keeping their JSON types.
3. Use `cjson_print_buffered()` to serialize the object into a 256-byte transmit buffer, with two bytes reserved for CRLF. Append the line ending and send the result using the blocking `HAL_UART_Transmit()`.
4. Free the input and output JSON trees. The main program checks the [returned status](Application/app.h). After success, it prints a heartbeat once per second. A failed demo enters `Error_Handler()`.

The CM7 Makefile builds the application and JSON middleware. Its `-u _printf_float` linker option enables floating-point formatting in Newlib Nano for the serializer's `%g` conversion.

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
3. **Open the serial terminal before resetting the board.** The firmware sends the JSON once just after startup. Expect the following output.

```text
{"status":"ok","echo_device":"STM32H7","echo_temp":36.5,"echo_online":true}
[CM7] System Running...
```

Check that `echo_temp` is the number `36.5` and `echo_online` is the Boolean `true`, both without quotes. Expect one `System Running...` line about every second after that. If you see the heartbeat, keep the terminal open and reset again to capture the JSON. If neither message appears, check PA9 to adapter RX, the ground connection, the serial settings, and dual-core startup.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
