[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 Multi-Touch Drawing on an RGB LCD

## Objective

This project adds capacitive touch input to the [RGB LCD display test in project 027](../027_LTDC_DMA2D_RGB_LCD_Display_Test/README.md). The Cortex-M7 (CM7) polls the touch controller, maps contact coordinates to an 800 × 480 white canvas, and draws red strokes between successive positions. The Cortex-M4 (CM4) takes part in startup synchronization through HSEM 0, initializes the HAL, and enters an empty loop.

After reset, the canvas stays white until you touch it. Start with one finger to check position and direction, then use several fingers to check whether the screen shows multiple strokes at once.

## Hardware connections

Use an STM32H757XIH6 board with external SDRAM and a capacitive RGB touchscreen compatible with the configured display timing. The display and touch controller use separate signals. Check the RGB data lines against the [CubeMX project](STM32H757XIH6.ioc) and the touch interface against the [software I²C driver](CM7/BSP/TOUCH/ctiic.c).

| Function | Pins | Connections |
|---|---|---|
| Touch communication | PB10, PB11 | GPIO signals for I²C SCL and SDA respectively |
| Touch control | PB12, PB5 | Controller RESET and INT respectively. The firmware polls for coordinates. |
| Panel control | PI11, PH5, PB0 | Panel power, reset, and backlight respectively |
| LTDC timing | PI14, PI12, PI13, PK7 | Pixel clock, horizontal sync, vertical sync, and data enable respectively |
| USART1 logging | PA9 | Connect to RX on a 3.3 V USB-to-serial adapter and connect the grounds. Use `115200 8N1` with hardware flow control off. |

## From touch coordinates to strokes

1. The [CM7 main program](CM7/Core/Src/main.c) initializes GPIO, USART1, FMC, LTDC, and DMA2D. The [FMC setup](CM7/Core/Src/fmc.c) calls `SDRAM_Init()`. LTDC layer 0 reads RGB565 pixels starting at `0xD0000000` in external SDRAM.
2. The [LTDC setup](CM7/Core/Src/ltdc.c) reads PJ6, PK2, and PK6 to identify the panel before switching these pins to their display functions. CubeMX sets the resolution to 800 × 480 and the pixel clock to about 33.33 MHz. Reading the panel ID does not automatically change the timing.
3. The [drawing application](CM7/Application/app_rgb_touch.c) calls `LCD_Init()` before initializing the touch interface. The [touch driver](CM7/BSP/TOUCH/touch.c) tries [GT9xxx](CM7/BSP/TOUCH/gt9xxx.c) first. If identification fails, it tries [FT5206 or FT5426](CM7/BSP/TOUCH/ft5206.c). It then selects the scan function for the detected controller.
4. `AppRgbTouch_Poll()` checks the status and coordinates of each contact. The application saves the previous position for each active contact and calls [`LCD_FillCircle()`](CM7/BSP/LCD/lcd.c) along the path to the new position. Each filled red circle has a radius of two pixels. When the application detects a release, it discards that contact's previous position and leaves the stroke on the canvas.
5. The main loop waits 5 ms after each pass. The drivers read the controller less often when idle. Communication and drawing also take time, so the delay alone does not determine the sampling rate.

The application normally handles up to five contacts. It checks up to ten when the panel ID is `0x1018`. The GT9xxx driver enables ten contacts only for product ID `9271`. The FT driver reads up to five. Both the panel ID and controller therefore limit how many strokes the application can draw at once.

## Build and flash

Add GNU Make and the Arm GNU Toolchain to `PATH`. Run the following command from the project directory.

```sh
make -C Makefile
```

The default command-line build and the VS Code [Build All task](.vscode/tasks.json) place the CM4 image in different directories.

| Core | Default command-line output | VS Code output | Flash start address |
|---|---|---|---|
| CM7 | `Makefile/CM7/build-lcd-demo/` | `Makefile/CM7/build-lcd-demo/` | `0x08000000` |
| CM4 | `Makefile/CM4/build/` | `Makefile/CM4/build-lcd-demo/` | `0x08100000` |

Enable boot for both cores and program `STM32H757XIH6_CM7.hex` and `STM32H757XIH6_CM4.hex`. For `.bin` files, use the start addresses in the table. In VS Code, `Flash 028 RGB Touch (CM7 + CM4)` builds both images and runs the [J-Link script](.vscode/flash-lcd-demo.jlink) to program, reset, and start the board. Adjust the J-Link path in the task to match your installation. For [Cortex-Debug](.vscode/launch.json), check `serverpath` and resume execution when CM7 stops at `main`.

## Check the board

Open the serial terminal and reset the board. CM7 prints `LCD ID:XXXX`, where `XXXX` represents the four hexadecimal digits of the panel ID. During the GT9xxx probe, it also prints `CTP ID:` followed by the product identifier it read. Successful touch initialization prints `Touch OK, white canvas ready.`.

| Action | Expected result |
|---|---|
| Press near the center, slide right, then move down. | The red line follows both movements. Check for swapped or reversed axes. |
| Lift all fingers, pause, then draw elsewhere. | The next stroke starts at the new contact point with no line connecting the two strokes. |
| Slide two fingers in parallel at different positions. | Two red traces appear on the canvas. |
| Reset the board. | The old strokes disappear and the white canvas returns. |

If the screen displays `TOUCH INIT FAIL` in red, check the controller model, PB10 and PB11 wiring, and the reset signal on PB12. If initialization succeeds but strokes appear in the wrong place, check the panel orientation, resolution, and coordinate mapping in the selected driver.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
