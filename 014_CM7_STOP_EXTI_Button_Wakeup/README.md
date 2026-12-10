[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 CM7 STOP Mode and EXTI Button Wakeup Lab

## Overview

This lab uses a button on PA8 to put the Cortex-M7 (CM7) into D1-domain STOP mode. The first press requests STOP entry. The next press wakes CM7 through EXTI8. USART1 logs show when the core enters STOP, wakes, and resumes normal execution. Cortex-M4 (CM4) synchronizes startup with CM7 through HSEM 0 and then enters an empty loop.

## STOP entry and wakeup sequence

1. [GPIO initialization](CM7/Core/Src/gpio.c) configures PA8 with an internal pull-down and a rising-edge interrupt. [`EXTI9_5_IRQHandler()`](CM7/Core/Src/stm32h7xx_it.c) passes EXTI8 to HAL.
2. The EXTI callback in the [CM7 main program](CM7/Core/Src/main.c) filters repeat events using a 120 ms interval. During normal execution, the callback only sets the STOP request flag. The main loop checks the flag after its current 1000 ms delay, so STOP entry can take roughly a second after the press.
3. `Enter_Stop_Test()` logs the request, suspends the HAL tick, and clears pending events. It then requests STOP for the D1 domain using `PWR_STOPENTRY_WFI`. This runtime low-power request targets D1. CM4 continues to execute its empty loop after dual-core startup synchronization.
4. The next rising edge on PA8 wakes CM7. The EXTI callback skips setting a new STOP request during wakeup. When the STOP call returns, the program resumes the HAL tick, restores the system clock, reinitializes USART1, and restarts the 120 ms debounce interval from the wakeup time. Periodic serial output then resumes.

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

1. Confirm that the board supplies the 25 MHz external clock expected by the HSE bypass configuration and that booting is enabled for both cores. Use SWD to program each image into its Flash region. If you program the images separately, preserve the first region when programming the second.
2. Connect the board's USART1 TX (PA9) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. PA10 is USART1 RX and can be left unconnected when observing the log. Set the serial terminal to 115200 baud, 8 data bits, no parity, one stop bit, and no hardware flow control.
3. Verify that pressing KEY drives PA8 from low to high. Open the serial terminal and reset the board. Expect `[LP] Press KEY to enter STOP.` followed by `[CM7] System Running...` about once per second.
4. Press KEY once and wait for `[LP] Enter STOP. Press KEY again to wake.` The periodic lines should pause. Release the button and press it again to generate another rising edge. Expect `[LP] Wakeup. System clock restored.` followed by the resumed periodic output.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
