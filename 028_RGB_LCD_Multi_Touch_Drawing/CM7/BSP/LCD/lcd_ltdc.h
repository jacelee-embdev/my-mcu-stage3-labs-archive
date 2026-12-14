/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Original board example attribution: Waiken-Smart.
 *
 * @file lcd_ltdc.h
 *
 * @par dependencies
 * - stdint.h
 * - stm32h7xx_hal.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declares LTDC configuration and frame-buffer drawing interfaces.
 *
 * Processing flow:
 *
 * Select the board configuration and initialize LTDC.
 * Use the configured SDRAM frame buffer for the RGB display.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __LCD_LTDC_H__
#define __LCD_LTDC_H__

/********************************** Includes **********************************/

#include <stdint.h>                       /* C standard library               */

#include "stm32h7xx_hal.h"                /* MCU SDK / HAL                    */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define LCD_USE_800X1280_PANEL  (0U)      /* Force the 800 x 1280 panel.      */
#define BSP_USE_CUBEMX_LTDC    (1U)       /* Use generated LTDC setup.        */

#define LTDC_PIXFORMAT_ARGB8888        (0X00U)  /* ARGB8888 format.           */
#define LTDC_PIXFORMAT_RGB888          (0X01U)  /* RGB888 format.             */
#define LTDC_PIXFORMAT_RGB565          (0X02U)  /* RGB565 format.             */
#define LTDC_PIXFORMAT_ARGB1555        (0X03U)  /* ARGB1555 format.           */
#define LTDC_PIXFORMAT_ARGB4444        (0X04U)  /* ARGB4444 format.           */
#define LTDC_PIXFORMAT_L8              (0X05U)  /* L8 format.                 */
#define LTDC_PIXFORMAT_AL44            (0X06U)  /* AL44 format.               */
#define LTDC_PIXFORMAT_AL88            (0X07U)  /* AL88 format.               */

/* Pixel format. */
#define LTDC_PIXEL_FORMAT          (LTDC_PIXEL_FORMAT_RGB565)
/* Layer color. */
#define LTDC_BACKGROUND_COLOR      (0X00000000U)
/* SDRAM base. */
#define LTDC_FRAME_BUFFER_ADDRESS  (0XD0000000U)

#define LTDC_DE_GPIO_PORT        GPIOK    /* DE GPIO port.                    */
#define LTDC_DE_GPIO_PIN         GPIO_PIN_7  /* DE GPIO pin.                  */
#define LTDC_DE_GPIO_CLK_ENABLE()                                              \
    do                                                                         \
    {                                                                          \
        __HAL_RCC_GPIOK_CLK_ENABLE();                                          \
    } while (0)

#define LTDC_VSYNC_GPIO_PORT     GPIOI    /* VSYNC GPIO port.                 */
#define LTDC_VSYNC_GPIO_PIN      GPIO_PIN_13  /* VSYNC GPIO pin.              */
#define LTDC_VSYNC_GPIO_CLK_ENABLE()                                           \
    do                                                                         \
    {                                                                          \
        __HAL_RCC_GPIOI_CLK_ENABLE();                                          \
    } while (0)

#define LTDC_HSYNC_GPIO_PORT     GPIOI    /* HSYNC GPIO port.                 */
#define LTDC_HSYNC_GPIO_PIN      GPIO_PIN_12  /* HSYNC GPIO pin.              */
#define LTDC_HSYNC_GPIO_CLK_ENABLE()                                           \
    do                                                                         \
    {                                                                          \
        __HAL_RCC_GPIOI_CLK_ENABLE();                                          \
    } while (0)

#define LTDC_CLK_GPIO_PORT       GPIOI    /* CLK GPIO port.                   */
#define LTDC_CLK_GPIO_PIN        GPIO_PIN_14  /* CLK GPIO pin.                */
#define LTDC_CLK_GPIO_CLK_ENABLE()                                             \
    do                                                                         \
    {                                                                          \
        __HAL_RCC_GPIOI_CLK_ENABLE();                                          \
    } while (0)

#define LTDC_BL_GPIO_PORT        GPIOB    /* BL GPIO port.                    */
#define LTDC_BL_GPIO_PIN         GPIO_PIN_0  /* BL GPIO pin.                  */
#define LTDC_BL_GPIO_CLK_ENABLE()                                              \
    do                                                                         \
    {                                                                          \
        __HAL_RCC_GPIOB_CLK_ENABLE();                                          \
    } while (0)

#define LTDC_RST_GPIO_PORT       GPIOH    /* RST GPIO port.                   */
#define LTDC_RST_GPIO_PIN        GPIO_PIN_5  /* RST GPIO pin.                 */
#define LTDC_RST_GPIO_CLK_ENABLE()                                             \
    do                                                                         \
    {                                                                          \
        __HAL_RCC_GPIOH_CLK_ENABLE();                                          \
    } while (0)

#define LTDC_BL(enabled)                                                       \
    do                                                                         \
    {                                                                          \
        (enabled) ?                                                            \
            HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN,             \
                              GPIO_PIN_SET) :                                  \
            HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN,             \
                              GPIO_PIN_RESET);                                 \
    } while (0)

#define LTDC_RST(enabled)                                                      \
    do                                                                         \
    {                                                                          \
        (enabled) ?                                                            \
            HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN,           \
                              GPIO_PIN_SET) :                                  \
            HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN,           \
                              GPIO_PIN_RESET);                                 \
    } while (0)

typedef struct ltdc_device
{
    uint32_t     panel_width;        /* Physical width.                       */
    uint32_t    panel_height;        /* Physical height.                      */
    uint16_t     hsync_width;        /* Horizontal sync width.                */
    uint16_t     vsync_width;        /* Vertical sync width.                  */
    uint16_t    h_back_porch;        /* Horizontal back porch.                */
    uint16_t    v_back_porch;        /* Vertical back porch.                  */
    uint16_t   h_front_porch;        /* Horizontal front porch.               */
    uint16_t   v_front_porch;        /* Vertical front porch.                 */
    uint8_t     active_layer;        /* Drawing layer.                        */
    uint8_t        direction;        /* Display orientation.                  */
    uint16_t           width;        /* Logical width.                        */
    uint16_t          height;        /* Logical height.                       */
    uint32_t bytes_per_pixel;        /* Bytes per pixel.                      */
    uint8_t     pixel_format;        /* LTDC pixel format.                    */
} ltdc_device_t;

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

extern ltdc_device_t g_ltdc_device;

/**
 * @brief Enable or disable LTDC output.
 * @param[in] enabled : Nonzero enables the output. Zero disables it.
 */
void LTDC_SetEnabled(uint8_t enabled);

/**
 * @brief Change layer visibility and reload the registers.
 * @param[in] layer   : LTDC layer index.
 * @param[in] enabled : Nonzero enables the output. Zero disables it.
 */
void LTDC_SetLayerEnabled(uint8_t layer, uint8_t enabled);

/**
 * @brief Select the layer used for drawing.
 * @param[in] layer : LTDC layer index.
 */
void LTDC_SelectLayer(uint8_t layer);

/**
 * @brief Set the LTDC logical orientation.
 * @param[in] direction : Orientation selector.
 * @note Use 0 for portrait and 1 for landscape.
 */
void LTDC_SetDisplayDirection(uint8_t direction);

/**
 * @brief Write one RGB565 pixel when its frame-buffer address is valid.
 * @param[in] x     : Horizontal coordinate in pixels.
 * @param[in] y     : Vertical coordinate in pixels.
 * @param[in] color : Color encoded in the current pixel format.
 */
void LTDC_DrawPoint(uint16_t x, uint16_t y, uint32_t color);

/**
 * @brief Read one RGB565 pixel from the active frame buffer.
 * @param[in] x : Horizontal coordinate in pixels.
 * @param[in] y : Vertical coordinate in pixels.
 * @return Pixel color, or zero if the point cannot be accessed.
 */
uint32_t LTDC_ReadPoint(uint16_t x, uint16_t y);

/**
 * @brief Fill an inclusive rectangle using DMA2D.
 * @param[in] start_x : Starting horizontal coordinate.
 * @param[in] start_y : Starting vertical coordinate.
 * @param[in] end_x   : Inclusive ending horizontal coordinate.
 * @param[in] end_y   : Inclusive ending vertical coordinate.
 * @param[in] color   : Color encoded in the current pixel format.
 */
void LTDC_Fill(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Copy RGB565 pixels into a rectangle using DMA2D.
 * @param[in] start_x  : Starting horizontal coordinate.
 * @param[in] start_y  : Starting vertical coordinate.
 * @param[in] end_x    : Inclusive ending horizontal coordinate.
 * @param[in] end_y    : Inclusive ending vertical coordinate.
 * @param[in] p_pixels : Source buffer with one RGB565 value per pixel.
 */
void LTDC_FillPixels(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    const uint16_t                                                    *p_pixels
                                                                              );

/**
 * @brief Fill the entire logical display area.
 * @param[in] color : Color encoded in the current pixel format.
 */
void LTDC_Clear(uint32_t color);

/**
 * @brief Apply the LTDC pixel clock settings using PLL3.
 * @param[in] pll3_n : PLL3 multiplier.
 * @param[in] pll3_m : PLL3 input divider.
 * @param[in] pll3_r : PLL3 output divider.
 * @return Zero on HAL success, otherwise one.
 */
uint8_t LTDC_ConfigureClock(uint32_t pll3_n, uint32_t pll3_m, uint32_t pll3_r);

/**
 * @brief Set a layer position and size.
 * @param[in] layer   : LTDC layer index.
 * @param[in] start_x : Starting horizontal coordinate.
 * @param[in] start_y : Starting vertical coordinate.
 * @param[in] width   : Width in pixels.
 * @param[in] height  : Height in pixels.
 */
void LTDC_ConfigureLayerWindow(
    uint8_t                                                               layer,
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              width,
    uint16_t                                                             height
                                                                              );

/**
 * @brief Configure the frame buffer and layer blending.
 * @param[in] layer            : LTDC layer index.
 * @param[in] buffer_address   : Frame-buffer base address.
 * @param[in] pixel_format     : LTDC pixel format.
 * @param[in] alpha            : Layer alpha.
 * @param[in] default_alpha    : Layer default alpha.
 * @param[in] blend_factor_1   : First blending factor selector.
 * @param[in] blend_factor_2   : Second blending factor selector.
 * @param[in] background_color : Layer background color.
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
                                                                              );

/**
 * @brief Read the panel identifier from the GPIO straps.
 * @return Panel identifier, or zero for an unrecognized strap.
 */
uint16_t LTDC_ReadPanelId(void);

/**
 * @brief Configure panel timing, layer zero, and panel reset.
 */
void LTDC_Init(void);

/********************************* Declaring **********************************/

#endif  /* __LCD_LTDC_H__ */
