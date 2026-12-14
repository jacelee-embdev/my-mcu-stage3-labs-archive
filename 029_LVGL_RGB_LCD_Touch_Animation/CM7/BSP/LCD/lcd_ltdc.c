/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Original board example attribution: Waiken-Smart.
 *
 * @file lcd_ltdc.c
 *
 * @par dependencies
 * - lcd_ltdc.h
 * - stddef.h
 * - ltdc.h
 * - bsp_delay.h
 * - lcd.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Implements panel identification, LTDC setup, and DMA2D fills.
 *
 * Processing flow:
 *
 * Detect the panel and apply its timing and GPIO sequence.
 * Transform drawing coordinates and write the SDRAM frame buffer.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "lcd_ltdc.h"                     /* Module header                    */

#include <stddef.h>                       /* C standard library               */

#include "ltdc.h"                         /* Generated LTDC interface         */

#include "bsp_delay.h"                    /* User modules                     */
#include "lcd.h"

/********************************** Includes **********************************/

/********************************* Declaring **********************************/

static uint32_t *sg_p_ltdc_frame_buffers[2];
ltdc_device_t g_ltdc_device;

/**
 * @brief Configure the panel control GPIO outputs.
 */
#if !BSP_USE_CUBEMX_LTDC
static void LTDC_InitGpio(void);
#endif

/********************************* Declaring **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Enable or disable LTDC output.
 */
void LTDC_SetEnabled(uint8_t enabled)
{
    if (enabled)
    {
        __HAL_LTDC_ENABLE(&hltdc);
    }
    else
    {
        __HAL_LTDC_DISABLE(&hltdc);
    }
}

/**
 * @brief Change layer visibility and reload the registers.
 */
void LTDC_SetLayerEnabled(uint8_t layer, uint8_t enabled)
{
    if (enabled)
    {
        __HAL_LTDC_LAYER_ENABLE(&hltdc, layer);
    }
    else
    {
        __HAL_LTDC_LAYER_DISABLE(&hltdc, layer);
    }

    __HAL_LTDC_RELOAD_CONFIG(&hltdc);
}

/**
 * @brief Select the layer used for drawing.
 */
void LTDC_SelectLayer(uint8_t layer)
{
    g_ltdc_device.active_layer = layer;
}

/**
 * @brief Set the LTDC logical orientation.
 * @note Use 0 for portrait and 1 for landscape.
 */
void LTDC_SetDisplayDirection(uint8_t direction)
{
    g_ltdc_device.direction = direction;

    if (0 == direction)
    {
        g_ltdc_device.width = g_ltdc_device.panel_height;
        g_ltdc_device.height = g_ltdc_device.panel_width;
    }
    else if (1 == direction)
    {
        g_ltdc_device.width = g_ltdc_device.panel_width;
        g_ltdc_device.height = g_ltdc_device.panel_height;
    }
}

/**
 * @brief Resolve a logical point to its RGB565 frame-buffer address.
 * @param[in] x : Horizontal coordinate in pixels.
 * @param[in] y : Vertical coordinate in pixels.
 * @return Address of the pixel, or NULL if the point cannot be accessed.
 */
static volatile uint16_t *LTDC_GetPixel(uint16_t x, uint16_t y)
{
    const uint8_t layer = g_ltdc_device.active_layer;
    uint32_t physical_x = x;
    uint32_t physical_y = y;

    if ((x >= g_ltdc_device.width) || (y >= g_ltdc_device.height) ||
        (layer >= sizeof(sg_p_ltdc_frame_buffers) /
                  sizeof(sg_p_ltdc_frame_buffers[0])) ||
        (NULL == sg_p_ltdc_frame_buffers[layer]) ||
        (LTDC_PIXFORMAT_RGB565 != g_ltdc_device.pixel_format))
    {
        return NULL;
    }

    if (0U == g_ltdc_device.direction)
    {
        physical_x = y;
        physical_y = g_ltdc_device.panel_height - 1U - x;
    }

    volatile uint16_t *const p_buffer =
        (volatile uint16_t *)sg_p_ltdc_frame_buffers[layer];
    return &p_buffer[physical_y * g_ltdc_device.panel_width + physical_x];
}

/**
 * @brief Write one RGB565 pixel when its frame-buffer address is valid.
 */
void LTDC_DrawPoint(uint16_t x, uint16_t y, uint32_t color)
{
    volatile uint16_t *const p_pixel = LTDC_GetPixel(x, y);

    if (NULL != p_pixel)
    {
        *p_pixel = (uint16_t)color;
    }
}

/**
 * @brief Read one RGB565 pixel from the active frame buffer.
 * @return Pixel color, or zero if the point cannot be accessed.
 */
uint32_t LTDC_ReadPoint(uint16_t x, uint16_t y)
{
    const volatile uint16_t *const p_pixel = LTDC_GetPixel(x, y);

    if (NULL == p_pixel)
    {
        return 0U;
    }

    return *p_pixel;
}

/**
 * @brief Fill an inclusive rectangle using DMA2D.
 */
void LTDC_Fill(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    uint32_t                                                              color
                                                                               )
{
    uint32_t physical_start_x    = 0;
    uint32_t physical_start_y    = 0;
    uint32_t physical_end_x      = 0;
    uint32_t physical_end_y      = 0;
    uint32_t timeout             = 0;
    uint16_t output_offset       = 0;
    uint32_t destination_address = 0;

    if (g_ltdc_device.direction)
    {
        physical_start_x = start_x;
        physical_start_y = start_y;
        physical_end_x = end_x;
        physical_end_y = end_y;
    }
    else
    {
        if (end_x >= g_ltdc_device.panel_height)
        {
            end_x = g_ltdc_device.panel_height - 1;
        }

        if (start_x >= g_ltdc_device.panel_height)
        {
            start_x = g_ltdc_device.panel_height - 1;
        }

        physical_start_x = start_y;
        physical_start_y = g_ltdc_device.panel_height - end_x - 1;
        physical_end_x = end_y;
        physical_end_y = g_ltdc_device.panel_height - start_x - 1;
    }

    output_offset = g_ltdc_device.panel_width -
                    (physical_end_x - physical_start_x + 1);
    destination_address =
        ((uint32_t)sg_p_ltdc_frame_buffers[g_ltdc_device.active_layer] +
         g_ltdc_device.bytes_per_pixel *
         (g_ltdc_device.panel_width * physical_start_y + physical_start_x));

    __HAL_RCC_DMA2D_CLK_ENABLE();

    /* Program and start the DMA2D transfer. */
    DMA2D->CR &= ~(DMA2D_CR_START);
    DMA2D->CR = DMA2D_R2M;
    DMA2D->OPFCCR = LTDC_PIXEL_FORMAT;
    DMA2D->OOR = output_offset;

    DMA2D->OMAR = destination_address;
    DMA2D->NLR = (physical_end_y - physical_start_y + 1) |
                 ((physical_end_x - physical_start_x + 1) << 16);
    DMA2D->OCOLR = color;
    DMA2D->CR |= DMA2D_CR_START;

    /* Wait for completion or the existing poll limit. */
    while (0 == (DMA2D->ISR & (DMA2D_FLAG_TC)))
    {
        timeout++;

        if (timeout > 0X1FFFFF)
        {
            break;
        }
    }

    DMA2D->IFCR |= DMA2D_FLAG_TC;
}

/**
 * @brief Copy RGB565 pixels into a rectangle using DMA2D.
 */
void LTDC_FillPixels(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    const uint16_t                                                    *p_pixels
                                                                               )
{
    uint32_t physical_start_x    = 0;
    uint32_t physical_start_y    = 0;
    uint32_t physical_end_x      = 0;
    uint32_t physical_end_y      = 0;
    uint32_t timeout             = 0;
    uint16_t output_offset       = 0;
    uint32_t destination_address = 0;

    if (g_ltdc_device.direction)
    {
        physical_start_x = start_x;
        physical_start_y = start_y;
        physical_end_x = end_x;
        physical_end_y = end_y;
    }
    else
    {
        physical_start_x = start_y;
        physical_start_y = g_ltdc_device.panel_height - end_x - 1;
        physical_end_x = end_y;
        physical_end_y = g_ltdc_device.panel_height - start_x - 1;
    }

    output_offset = g_ltdc_device.panel_width -
                    (physical_end_x - physical_start_x + 1);
    destination_address =
        ((uint32_t)sg_p_ltdc_frame_buffers[g_ltdc_device.active_layer] +
         g_ltdc_device.bytes_per_pixel *
         (g_ltdc_device.panel_width * physical_start_y + physical_start_x));

    __HAL_RCC_DMA2D_CLK_ENABLE();

    /* Program and start the DMA2D transfer. */
    DMA2D->CR &= ~(DMA2D_CR_START);
    DMA2D->CR = DMA2D_M2M;
    DMA2D->FGPFCCR = LTDC_PIXEL_FORMAT;
    DMA2D->FGOR = 0;
    DMA2D->OOR = output_offset;

    DMA2D->FGMAR = (uint32_t)p_pixels;
    DMA2D->OMAR = destination_address;
    DMA2D->NLR = (physical_end_y - physical_start_y + 1) |
                 ((physical_end_x - physical_start_x + 1) << 16);
    DMA2D->CR |= DMA2D_CR_START;

    /* Wait for completion or the existing poll limit. */
    while (0 == (DMA2D->ISR & (DMA2D_FLAG_TC)))
    {
        timeout++;

        if (timeout > 0X1FFFFF)
        {
            break;
        }
    }

    DMA2D->IFCR |= DMA2D_FLAG_TC;
}

/**
 * @brief Fill the entire logical display area.
 */
void LTDC_Clear(uint32_t color)
{
    LTDC_Fill(0, 0, g_ltdc_device.width - 1, g_ltdc_device.height - 1, color);
}

/**
 * @brief Apply the LTDC pixel clock settings using PLL3.
 * @return Zero on HAL success, otherwise one.
 */
uint8_t LTDC_ConfigureClock(uint32_t pll3_n, uint32_t pll3_m, uint32_t pll3_r)
{
    RCC_PeriphCLKInitTypeDef clock_config;

    clock_config.PeriphClockSelection = RCC_PERIPHCLK_LTDC;
    clock_config.PLL3.PLL3M = pll3_m;
    clock_config.PLL3.PLL3N = pll3_n;
    clock_config.PLL3.PLL3P = 2;
    clock_config.PLL3.PLL3Q = 2;
    clock_config.PLL3.PLL3R = pll3_r;

    if (HAL_RCCEx_PeriphCLKConfig(&clock_config) == HAL_OK)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

/**
 * @brief Set a layer position and size.
 */
void LTDC_ConfigureLayerWindow(
    uint8_t                                                               layer,
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              width,
    uint16_t                                                             height
                                                                               )
{
    HAL_LTDC_SetWindowPosition(&hltdc, start_x, start_y, layer);
    HAL_LTDC_SetWindowSize(&hltdc, width, height, layer);

    if (1280 == g_ltdc_device.panel_height && 0 == layer)
    {
        LTDC_Layer1->CFBLR = (width * 4 << 16) | (width * 4 + 7);
    }
}

/**
 * @brief Configure the frame buffer and layer blending.
 */
void LTDC_ConfigureLayer(
    uint8_t                                                               layer,
    uint32_t                                                     buffer_address,
    uint8_t                                                        pixel_format,
    uint8_t                                                               alpha,
    uint8_t                                                       default_alpha,
    uint8_t                                                      blend_factor_1,
    uint8_t                                                      blend_factor_2,
    uint32_t                                                   background_color
                                                                               )
{
    LTDC_LayerCfgTypeDef layer_config;

    layer_config.WindowX0 = 0;
    layer_config.WindowY0 = 0;
    layer_config.WindowX1 = g_ltdc_device.panel_width;
    layer_config.WindowY1 = g_ltdc_device.panel_height;
    layer_config.PixelFormat = pixel_format;
    layer_config.Alpha = alpha;
    layer_config.Alpha0 = default_alpha;
    layer_config.BlendingFactor1 = (uint32_t)blend_factor_1 << 8;
    layer_config.BlendingFactor2 = (uint32_t)blend_factor_2;
    layer_config.FBStartAdress = buffer_address;
    layer_config.ImageWidth = g_ltdc_device.panel_width;
    layer_config.ImageHeight = g_ltdc_device.panel_height;
    layer_config.Backcolor.Red = (uint8_t)(background_color & 0X00FF0000) >> 16;
    layer_config.Backcolor.Green = (uint8_t)(background_color & 0X0000FF00) >>
        8;
    layer_config.Backcolor.Blue = (uint8_t)background_color & 0X000000FF;
    HAL_LTDC_ConfigLayer(&hltdc, &layer_config, layer);
}

/**
 * @brief Read the panel identifier from the GPIO straps.
 * @return Panel identifier, or zero for an unrecognized strap.
 */
uint16_t LTDC_ReadPanelId(void)
{
    uint8_t panel_index = 0;

    GPIO_InitTypeDef gpio_config;

    __HAL_RCC_GPIOJ_CLK_ENABLE();
    __HAL_RCC_GPIOK_CLK_ENABLE();

    gpio_config.Pin = GPIO_PIN_6;
    gpio_config.Mode = GPIO_MODE_INPUT;
    gpio_config.Pull = GPIO_PULLUP;
    gpio_config.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOJ, &gpio_config);

    gpio_config.Pin = GPIO_PIN_2 | GPIO_PIN_6;
    HAL_GPIO_Init(GPIOK, &gpio_config);

    Delay_Us(10);
    panel_index  = (uint8_t)HAL_GPIO_ReadPin(GPIOJ, GPIO_PIN_6);
    panel_index |= (uint8_t)HAL_GPIO_ReadPin(GPIOK, GPIO_PIN_2) << 1;
    panel_index |= (uint8_t)HAL_GPIO_ReadPin(GPIOK, GPIO_PIN_6) << 2;

    switch (panel_index)
    {
        case 0:
            return 0X4342;

        case 1:
            return 0X7084;

        case 2:
            return 0X7016;

        case 3:
            return 0X5571;

        case 4:
            return 0X4384;

        case 5:
            return 0X1018;

        default:
            return 0;
    }
}

/**
 * @brief Configure panel timing, layer zero, and panel reset.
 */
void LTDC_Init(void)
{
#if BSP_USE_CUBEMX_LTDC
    const LTDC_LayerCfgTypeDef *const p_layer = &hltdc.LayerCfg[0];

    /* Keep the panel timing and pixel clock selected by CubeMX. */
    g_ltdc_device.panel_width     = p_layer->ImageWidth;
    g_ltdc_device.panel_height    = p_layer->ImageHeight;
    g_ltdc_device.pixel_format    = (uint8_t)p_layer->PixelFormat;
    g_ltdc_device.bytes_per_pixel = sizeof(uint16_t);
    sg_p_ltdc_frame_buffers[0]    = (uint32_t *)p_layer->FBStartAdress;
#else
    LTDC_InitGpio();
    const uint16_t panel_id = g_lcd_device.id;

    /* Apply timing for the identified panel. */
    if (0X4342 == panel_id)
    {
        g_ltdc_device.panel_width = 480;
        g_ltdc_device.panel_height = 272;
        g_ltdc_device.hsync_width = 1;
        g_ltdc_device.h_back_porch = 40;
        g_ltdc_device.h_front_porch = 5;
        g_ltdc_device.vsync_width = 1;
        g_ltdc_device.v_back_porch = 8;
        g_ltdc_device.v_front_porch = 8;
        LTDC_ConfigureClock(300, 25, 33);
    }
    else if (0X7084 == panel_id)
    {
        g_ltdc_device.panel_width = 800;
        g_ltdc_device.panel_height = 480;
        g_ltdc_device.hsync_width = 1;
        g_ltdc_device.h_back_porch = 46;
        g_ltdc_device.h_front_porch = 210;
        g_ltdc_device.vsync_width = 1;
        g_ltdc_device.v_back_porch = 23;
        g_ltdc_device.v_front_porch = 22;
        LTDC_ConfigureClock(300, 25, 9);
    }
    else if (0X7016 == panel_id)
    {
        g_ltdc_device.panel_width = 1024;
        g_ltdc_device.panel_height = 600;
        g_ltdc_device.hsync_width = 20;
        g_ltdc_device.h_back_porch = 140;
        g_ltdc_device.h_front_porch = 160;
        g_ltdc_device.vsync_width = 3;
        g_ltdc_device.v_back_porch = 20;
        g_ltdc_device.v_front_porch = 12;
        LTDC_ConfigureClock(300, 25, 6);
    }
    else if (0X5571 == panel_id)
    {
        g_ltdc_device.panel_width = 720;
        g_ltdc_device.panel_height = 1280;
        g_ltdc_device.hsync_width = 10;
        g_ltdc_device.h_back_porch = 36;
        g_ltdc_device.h_front_porch = 46;
        g_ltdc_device.vsync_width = 5;
        g_ltdc_device.v_back_porch = 5;
        g_ltdc_device.v_front_porch = 16;
        LTDC_ConfigureClock(330, 25, 6);
    }
    else if (0X4384 == panel_id)
    {
        g_ltdc_device.panel_width = 800;
        g_ltdc_device.panel_height = 480;
        g_ltdc_device.hsync_width = 48;
        g_ltdc_device.h_back_porch = 88;
        g_ltdc_device.h_front_porch = 40;
        g_ltdc_device.vsync_width = 3;
        g_ltdc_device.v_back_porch = 32;
        g_ltdc_device.v_front_porch = 13;
        LTDC_ConfigureClock(300, 25, 9);
    }
    else if (0X8081 == panel_id)
    {
        g_ltdc_device.panel_width = 800;
        g_ltdc_device.panel_height = 1280;
        g_ltdc_device.hsync_width = 5;
        g_ltdc_device.h_back_porch = 20;
        g_ltdc_device.h_front_porch = 40;
        g_ltdc_device.vsync_width = 3;
        g_ltdc_device.v_back_porch = 20;
        g_ltdc_device.v_front_porch = 30;
        LTDC_ConfigureClock(300, 25, 5);
    }
    else if (0X1018 == panel_id)
    {
        g_ltdc_device.panel_width = 1280;
        g_ltdc_device.panel_height = 800;
        g_ltdc_device.hsync_width = 10;
        g_ltdc_device.h_back_porch = 140;
        g_ltdc_device.h_front_porch = 10;
        g_ltdc_device.vsync_width = 3;
        g_ltdc_device.v_back_porch = 10;
        g_ltdc_device.v_front_porch = 10;
        LTDC_ConfigureClock(300, 25, 5);
    }

    g_ltdc_device.pixel_format = LTDC_PIXEL_FORMAT;

    sg_p_ltdc_frame_buffers[0] = (uint32_t *)LTDC_FRAME_BUFFER_ADDRESS;
    g_ltdc_device.bytes_per_pixel = 2;

    hltdc.Instance = LTDC;

    if (0X8081 == panel_id)
    {
        hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AH;
    }
    else
    {
        hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
    }

    hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
    hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
    hltdc.State = HAL_LTDC_STATE_RESET;

    if (0X1018 == panel_id || 0X8081 == panel_id)
    {
        hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IIPC;
    }
    else
    {
        hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
    }

    hltdc.Init.HorizontalSync = g_ltdc_device.hsync_width - 1;
    hltdc.Init.VerticalSync = g_ltdc_device.vsync_width - 1;
    hltdc.Init.AccumulatedHBP = g_ltdc_device.hsync_width +
        g_ltdc_device.h_back_porch - 1;
    hltdc.Init.AccumulatedVBP = g_ltdc_device.vsync_width +
        g_ltdc_device.v_back_porch - 1;
    hltdc.Init.AccumulatedActiveW = g_ltdc_device.hsync_width +
        g_ltdc_device.h_back_porch + g_ltdc_device.panel_width - 1;
    hltdc.Init.AccumulatedActiveH = g_ltdc_device.vsync_width +
        g_ltdc_device.v_back_porch + g_ltdc_device.panel_height - 1;
    hltdc.Init.TotalWidth = g_ltdc_device.hsync_width +
        g_ltdc_device.h_back_porch + g_ltdc_device.panel_width +
        g_ltdc_device.h_front_porch - 1;
    hltdc.Init.TotalHeigh = g_ltdc_device.vsync_width +
        g_ltdc_device.v_back_porch + g_ltdc_device.panel_height +
        g_ltdc_device.v_front_porch - 1;
    hltdc.Init.Backcolor.Red = 0;
    hltdc.Init.Backcolor.Green = 0;
    hltdc.Init.Backcolor.Blue = 0;
    HAL_LTDC_Init(&hltdc);
    LTDC_ConfigureLayer(
        0,
        (uint32_t)sg_p_ltdc_frame_buffers[0],
        LTDC_PIXEL_FORMAT,
        255,
        0,
        6,
        7,
        0X000000);
    LTDC_ConfigureLayerWindow(
        0,
        0,
        0,
        g_ltdc_device.panel_width,
        g_ltdc_device.panel_height);
#endif

    LTDC_SetDisplayDirection(1U);
    LTDC_SelectLayer(0U);
    /* Pulse the panel reset line. */
    LTDC_RST(1);
    Delay_Ms(10);
    LTDC_RST(0);
    Delay_Ms(50);
    LTDC_RST(1);
    Delay_Ms(200);

    /* Show a cleared frame when the backlight turns on. */
    LTDC_Clear(LCD_COLOR_WHITE);
    LTDC_BL(1U);
}

#if !BSP_USE_CUBEMX_LTDC
/**
 * @brief Configure the panel power, backlight, and reset outputs.
 */
static void LTDC_InitGpio(void)
{
    GPIO_InitTypeDef gpio_config = {0};

    LTDC_BL_GPIO_CLK_ENABLE();
    LTDC_RST_GPIO_CLK_ENABLE();
    LCD_PWREN_GPIO_CLK_ENABLE();

    gpio_config.Pin = LTDC_BL_GPIO_PIN;
    gpio_config.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_config.Pull = GPIO_PULLUP;
    gpio_config.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(LTDC_BL_GPIO_PORT, &gpio_config);

    gpio_config.Pin = LTDC_RST_GPIO_PIN;
    HAL_GPIO_Init(LTDC_RST_GPIO_PORT, &gpio_config);

    gpio_config.Pin = LCD_PWREN_GPIO_PIN;
    HAL_GPIO_Init(LCD_PWREN_GPIO_PORT, &gpio_config);

    LCD_PWREN(1);
}
#endif

/**************************** Function Definitions ****************************/
