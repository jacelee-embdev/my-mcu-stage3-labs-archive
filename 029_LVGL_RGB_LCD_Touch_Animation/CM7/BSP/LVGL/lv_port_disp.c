/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Display port based on lv_port_disp_template.c from Example 39.
 *
 * @file lv_port_disp.c
 *
 * @par dependencies
 * - lv_port_disp.h
 * - stddef.h
 * - stdint.h
 * - lvgl.h
 * - lcd.h
 * - lcd_ltdc.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Connect LVGL partial rendering to the LTDC display.
 *
 * Processing flow:
 *
 * Select landscape orientation and read the logical LCD dimensions.
 * Register a draw buffer and a flush callback with LVGL.
 * Transfer each area to the LCD and signal completion to LVGL.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "lv_port_disp.h"          /* Module header                           */

#include <stddef.h>                /* C standard library                      */
#include <stdint.h>

#include "lvgl.h"                  /* Middleware                              */

#include "lcd.h"                   /* User modules                            */
#include "lcd_ltdc.h"

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define LVGL_PORT_LANDSCAPE    (1U)             /* LCD orientation selector.  */
#define LVGL_PORT_BUFFER_BYTES (800U * 400U)    /* Partial draw buffer size.  */

/********************************** Defines ***********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Select landscape orientation before reading the LCD dimensions.
 */
static void LVGLPort_SetDisplayDirection(void)
{
    LCD_SetDisplayDirection(LVGL_PORT_LANDSCAPE);
}

/**
 * @brief Transfer a rendered area to the LCD and release the LVGL buffer.
 *
 * @param[in,out] p_display : LVGL display requesting the flush.
 * @param[in]     p_area    : Inclusive bounds in logical LCD coordinates.
 * @param[in]     p_pixels  : Pixel data in row-major order.
 *
 * @note The landscape path expects an RGB565 pixel buffer.
 */
static void LVGLPort_FlushDisplay(
    lv_display_t    * const                                           p_display,
    const lv_area_t * const                                              p_area,
    uint8_t         * const                                            p_pixels
                                                                               )
{
    /*********** 1. Transfer the rendered area ************/
    if (0U != g_lcd_device.direction)
    {
        /* Write the entire landscape rectangle in one call. */
        LCD_FillPixels((uint16_t)p_area->x1, (uint16_t)p_area->y1,
                       (uint16_t)p_area->x2, (uint16_t)p_area->y2,
                       (const uint16_t *)p_pixels);
    }
    else
    {
        /* Let LTDC map each portrait coordinate to the frame buffer. */
#if LTDC_PIXFORMAT_ARGB8888 == LTDC_PIXEL_FORMAT
        const uint32_t *p_source = (const uint32_t *)p_pixels;
#else
        const uint16_t *p_source = (const uint16_t *)p_pixels;
#endif  /* LTDC_PIXEL_FORMAT */

        for (int y = p_area->y1; y <= p_area->y2; y++)
        {
            for (int x = p_area->x1; x <= p_area->x2; x++)
            {
#if LTDC_PIXFORMAT_ARGB8888 == LTDC_PIXEL_FORMAT
                const uint32_t color = *p_source++;
#elif LTDC_PIXFORMAT_RGB565 == LTDC_PIXEL_FORMAT
                const uint16_t color = *p_source++;
#else
                const uint16_t color = *p_source++;
#endif  /* LTDC_PIXEL_FORMAT */
                LTDC_DrawPoint((uint16_t)x, (uint16_t)y, color);
            }
        }
    }

    /************* 2. Signal flush completion *************/
    lv_display_flush_ready(p_display);
}

/**
 * @brief Register the LCD with LVGL for partial rendering.
 *
 * @note Initialize the LCD and LVGL before calling this function.
 *       The display uses a single static draw buffer.
 */
void LVGLPort_InitDisplay(void)
{
    /*************** 1. Set up the display ****************/
    LVGLPort_SetDisplayDirection();

    lv_display_t * const p_display =
        lv_display_create(g_lcd_device.width, g_lcd_device.height);

    if (NULL == p_display)
    {
        return;
    }

    lv_display_set_flush_cb(p_display, LVGLPort_FlushDisplay);

    /************ 2. Register the draw buffer *************/
    /* DMA2D reads this buffer directly from AXI SRAM. */
    static uint8_t s_draw_buffer[LVGL_PORT_BUFFER_BYTES]
        __attribute__((section(".lvgl_draw"), aligned(32)));

    lv_display_set_buffers(p_display, s_draw_buffer, NULL,
                           sizeof(s_draw_buffer),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
}

/**************************** Function Definitions ****************************/
