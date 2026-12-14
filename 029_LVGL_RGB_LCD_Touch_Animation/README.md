[简体中文](README_zh.md) | **English**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

# STM32H757XIH6 LVGL Touch Animations on an RGB LCD

## Objective

This project brings LVGL 9.3.0 to the STM32H757XIH6 and its 800 × 480 capacitive RGB touchscreen. The Cortex-M7 (CM7) runs the on-screen animation lab. Touch switches, mode buttons, and a speed slider control a moving ball and a breathing-light effect. The Cortex-M4 (CM4) synchronizes startup through HSEM 0, initializes the HAL, and enters an empty loop. The display and touch hardware use the same configuration as project 028. [Project 028 touch drawing demo](../028_RGB_LCD_Multi_Touch_Drawing/README.md)

## Hardware and wiring

Use a board with external SDRAM and a capacitive RGB touchscreen compatible with the configured 800 × 480 display timing. Check the display data lines and board settings against the CubeMX project. [CubeMX project](STM32H757XIH6.ioc)

| Function | Pins | Connection |
|---|---|---|
| Touch I²C | PB10, PB11 | Software I²C SCL and SDA |
| Touch control | PB12, PB5 | Touch controller RESET and INT |
| LCD control | PI11, PH5, PB0 | Panel power, reset, and backlight |
| LTDC timing | PI14, PI12, PI13, PK7 | Pixel clock, horizontal sync, vertical sync, and data enable |
| USART1 logging | PA9 | Connect to RX on a 3.3 V USB-to-serial adapter and connect the grounds. Use `115200 8N1` with hardware flow control off. |

## Display, touch, and animation

1. CM7 initializes FMC and external SDRAM, then configures LTDC and DMA2D. LTDC layer 0 reads its RGB565 frame buffer from `0xD0000000`. [CM7 entry point](CM7/Core/Src/main.c) · [LTDC configuration](CM7/Core/Src/ltdc.c)
2. LVGL uses `HAL_GetTick()` as its millisecond time source. The main loop calls `lv_timer_handler()`. The display port places one 320,000-byte partial draw buffer in the `.lvgl_draw` section of AXI SRAM. During a landscape flush, DMA2D copies the updated area into the SDRAM frame buffer. The callback then tells LVGL that it can reuse the draw buffer. [LVGL startup](CM7/Application/app_lvgl.c) · [Display port](CM7/BSP/LVGL/lv_port_disp.c)
3. The touch driver tries GT9xxx first and then the FT5206 family. The input port forwards the first valid contact and its pressed state to LVGL. It reports a release at the last valid position. [Touch driver](CM7/BSP/TOUCH/touch.c) · [LVGL input port](CM7/BSP/LVGL/lv_port_indev.c)
4. The animation timer has a 33 ms period. The application advances each effect using elapsed time and the selected speed, then requests a redraw of each visible preview that changed. The breathing light is drawn on the screen. [Interface and animation source](CM7/Application/app_ui.c)

## Build and flash

Add GNU Make and the Arm GNU Toolchain to `PATH`. Run the following command from the project directory. The project includes the LVGL source, configuration, and Chinese UI glyphs. [CM7 build configuration](Makefile/CM7/lvgl.mk) · [LVGL configuration](CM7/Middlewares_User/LVGL/GUI/lvgl/lv_conf.h)

```sh
make -C Makefile
```

| Core | Command-line output directory | VS Code output directory | Flash start address |
|---|---|---|---|
| CM7 | `Makefile/CM7/build-lcd-demo/` | `Makefile/CM7/build-lcd-demo/` | `0x08000000` |
| CM4 | `Makefile/CM4/build/` | `Makefile/CM4/build-lcd-demo/` | `0x08100000` |

Enable dual-core boot and program `STM32H757XIH6_CM7.hex` and `STM32H757XIH6_CM4.hex`. Use the start addresses in the table when programming `.bin` files. The VS Code task `Flash 029 LVGL Touch Animation (CM7 + CM4)` builds both images, then uses J-Link to program and reset the board. Adjust the J-Link executable in the task and `serverpath` in the debugger configuration to match your installation. [VS Code tasks](.vscode/tasks.json) · [Flash script](.vscode/flash-lcd-demo.jlink) · [Debug configuration](.vscode/launch.json)

## Check the board

| Action | Expected result |
|---|---|
| Reset the board. | The animation lab home screen appears with both effects stopped. |
| Turn on 轨迹小球 (Moving Ball), then tap its card. | The ball starts moving. In the detail view, switch between orbiting and moving back and forth, and set the speed from 0.5× to 2.0×. |
| Turn on 呼吸灯 (Breathing Light) and change the mode in its detail view. | Brightness cycles in breathing mode and stays steady in constant mode. Constant mode disables the speed slider. |
| Return home and tap 全部暂停 (Pause All). | The ball stops in place and the breathing light turns off. |

At startup, check USART1 for `LCD ID:XXXX`. During the GT9xxx probe, it also prints `CTP ID:` and the detected product identifier. If touch initialization fails, the interface still appears and displays 触摸未连接 (Touch disconnected).

## Third-party components

The project includes the license for LVGL 9.3.0 and the SIL Open Font License for the Noto Sans SC glyphs used in the interface. [LVGL license](CM7/Middlewares_User/LVGL/GUI/lvgl/LICENCE.txt) · [Glyph license](CM7/Application/app_ui_font_OFL.txt)

## License

This project is licensed under the **MIT License**. Copyright (c) 2026 JesMicro. See the [LICENSE](LICENSE) file in the project root for the full license text. Third-party components are subject to their respective licenses.
