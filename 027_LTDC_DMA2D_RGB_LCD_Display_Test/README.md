[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 RGB LCD Display Test with LTDC and DMA2D

## Objective

The Cortex-M7 (CM7) drives an 800 × 480 RGB LCD through LTDC and uses DMA2D to fill a frame buffer in external SDRAM. A repeating sequence of solid colors, color bars, landscape and portrait grids, and text helps check color order, screen boundaries, orientation, and font rendering. The Cortex-M4 (CM4) takes part in startup synchronization through HSEM 0, initializes the HAL, and enters an empty loop.

## Watch one cycle

After reset, expect a white screen followed by black about one second later. The [demo](CM7/LCD_DEMO/lcd_demo.c) displays 16 frames per cycle. The programmed hold times add up to 18 seconds, plus the time it takes to draw each frame.

| Frames | Expected display | What to check |
|---|---|---|
| 1–12 | White, black, blue, red, magenta, green, cyan, yellow, reddish brown, gray, light gray, and brown for about one second each | Look for uniform fills. Blue, red, and green should appear on frames 3, 4, and 6 respectively. |
| 13 | Eight vertical bars for about one second | From left to right, the bars are white, yellow, cyan, green, magenta, red, blue, and black. Each is 100 pixels wide. |
| 14–15 | Landscape and portrait grids, about one second each | Check the white border, center lines, and gray diagonals. In landscape, the top corners are red and green, and the bottom corners are blue and yellow, from left to right. The red marker moves to the bottom left in portrait mode. |
| 16 | Text on a white background in landscape for about three seconds | Check the 32-pixel heading `LTDC RGB DISPLAY`, the 24-, 16-, and 12-pixel samples, and the panel ID on the last line. The cycle then starts again with white. |

## Hardware and display operation

Use a board with external SDRAM and an RGB panel compatible with the configured timing. Check the data lines against the [CubeMX project](STM32H757XIH6.ioc). PI14 supplies the pixel clock, PI12 and PI13 carry horizontal and vertical sync, and PK7 carries data enable. PI11, PH5, and PB0 control panel power, reset, and backlight respectively.

1. After synchronizing both cores, the [CM7 main program](CM7/Core/Src/main.c) initializes GPIO, USART1, FMC, LTDC, and DMA2D. The [FMC setup](CM7/Core/Src/fmc.c) calls `SDRAM_Init()` to prepare external memory for the frame buffer.
2. The [LTDC setup](CM7/Core/Src/ltdc.c) powers the panel and reads PJ6, PK2, and PK6 to identify it before switching the pins to their LTDC alternate functions. The [driver configuration](CM7/BSP/LCD/lcd_ltdc.h) enables `BSP_USE_CUBEMX_LTDC` by default. This keeps the CubeMX settings of 800 × 480 pixels and a pixel clock of about 33.33 MHz. Check timing when changing panels. Reading the ID does not automatically change the resolution.
3. LTDC layer 0 reads RGB565 pixels starting at `0xD0000000`. One frame occupies `800 × 480 × 2 = 768000` bytes. The [display driver](CM7/BSP/LCD/lcd_ltdc.c) uses DMA2D to clear the screen and fill rectangles. In portrait mode, it changes the logical dimensions to 480 × 800 and maps coordinates back into the same frame buffer.
4. [LCD initialization](CM7/BSP/LCD/lcd.c) finishes setting up the panel and prints its ID through USART1. `LCDDemo_Init()` draws the first frame. The main loop calls `LCDDemo_Run()`, which checks `HAL_GetTick()` to decide when to advance.

## Build and flash

Add GNU Make and the Arm GNU Toolchain to `PATH`. Run the following command from the project directory.

```sh
make -C Makefile
```

The [CM7 Makefile](Makefile/CM7/Makefile) defaults to `LCD_DEMO=1`. The default command-line build and the VS Code [Build All task](.vscode/tasks.json) place the CM4 image in different directories.

| Core | Default command-line output | VS Code output | Flash start address |
|---|---|---|---|
| CM7 | `Makefile/CM7/build-lcd-demo/` | `Makefile/CM7/build-lcd-demo/` | `0x08000000` |
| CM4 | `Makefile/CM4/build/` | `Makefile/CM4/build-lcd-demo/` | `0x08100000` |

Enable boot for both cores and program `STM32H757XIH6_CM7.hex` and `STM32H757XIH6_CM4.hex`. When programming `.bin` files manually, use the addresses in the table. In VS Code, `Flash 027 LCD Demo (CM7 + CM4)` builds both images and runs the [J-Link script](.vscode/flash-lcd-demo.jlink) to program, reset, and start the board. Adjust the J-Link path in the task to match your installation. For [Cortex-Debug](.vscode/launch.json), also check `serverpath` and resume execution when CM7 stops at `main`.

## Check the serial output

Connect PA9 (USART1 TX) to RX on a 3.3 V USB-to-serial adapter and connect their grounds. Set the terminal to `115200 8N1` with hardware flow control off. The default demo prints `LCD ID:XXXX` once at startup. Compare the four hexadecimal digits with the last line on the text screen. If the backlight comes on but the image looks wrong, check the panel timing and SDRAM initialization first.

To check the serial output separately, run `make -C Makefile LCD_DEMO=0`. Program the CM7 image from `Makefile/CM7/build/` and keep the CM4 image in place. In this mode the main loop prints `[CM7] System Running...` about once per second and skips the display sequence.

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
