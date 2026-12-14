/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file gt9xxx.c
 *
 * @par dependencies
 * - gt9xxx.h
 * - stdio.h
 * - string.h
 * - stm32h7xx_hal.h
 * - bsp_delay.h
 * - ctiic.h
 * - lcd.h
 * - touch.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Implements the GT9xxx capacitive touch driver.
 *
 * Processing flow:
 *
 * Reset the controller, read its product ID, and select its point count.
 * Poll the status and point registers through software I2C.
 * Map controller positions to the active LCD orientation.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "gt9xxx.h"               /* Module header                            */

#include <stdio.h>                /* C standard library                       */
#include <string.h>

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

#include "bsp_delay.h"            /* User modules                             */
#include "ctiic.h"
#include "lcd.h"
#include "touch.h"

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define GT9XXX_RESET_PORT             GPIOB
#define GT9XXX_RESET_PIN              (GPIO_PIN_12)
#define GT9XXX_INT_PORT               GPIOB
#define GT9XXX_INT_PIN                (GPIO_PIN_5)

#define GT9XXX_WRITE_RESET(level)                                              \
    HAL_GPIO_WritePin(GT9XXX_RESET_PORT, GT9XXX_RESET_PIN,                     \
                      (0U != (level)) ? GPIO_PIN_SET : GPIO_PIN_RESET)

#define GT9XXX_I2C_WRITE              (0x28U)
#define GT9XXX_I2C_READ               (0x29U)
#define GT9XXX_CONTROL_REG            (0x8040U)
#define GT9XXX_PRODUCT_ID_REG         (0x8140U)
#define GT9XXX_TOUCH_STATUS_REG       (0x814EU)
#define GT9XXX_POINT_1_REG            (0x8150U)
#define GT9XXX_POINT_2_REG            (0x8158U)
#define GT9XXX_POINT_3_REG            (0x8160U)
#define GT9XXX_POINT_4_REG            (0x8168U)
#define GT9XXX_POINT_5_REG            (0x8170U)
#define GT9XXX_POINT_6_REG            (0x8178U)
#define GT9XXX_POINT_7_REG            (0x8180U)
#define GT9XXX_POINT_8_REG            (0x8188U)
#define GT9XXX_POINT_9_REG            (0x8190U)
#define GT9XXX_POINT_10_REG           (0x8198U)
#define GT9XXX_DEFAULT_POINTS         (5U)

static uint8_t sg_gt9xxx_max_points = GT9XXX_DEFAULT_POINTS;

static const uint16_t sg_gt9xxx_point_registers[TOUCH_POINT_CAPACITY] =
{
    GT9XXX_POINT_1_REG, GT9XXX_POINT_2_REG, GT9XXX_POINT_3_REG,
    GT9XXX_POINT_4_REG, GT9XXX_POINT_5_REG, GT9XXX_POINT_6_REG,
    GT9XXX_POINT_7_REG, GT9XXX_POINT_8_REG, GT9XXX_POINT_9_REG,
    GT9XXX_POINT_10_REG
};

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Write one or more bytes to a controller register.
 * @param[in] address : Register address.
 * @param[in] p_data  : Input buffer with at least length bytes.
 * @param[in] length  : Number of bytes to write.
 * @retval 0 All transmitted bytes were acknowledged.
 * @retval 1 A controller acknowledgement timed out.
 */
static uint8_t GT9xxx_WriteRegister(
                              uint16_t                                  address,
                              const uint8_t *                            p_data,
                              uint8_t                                    length
                                                                               )
{
    uint8_t result = 0U;

    CTIIC_Start();
    CTIIC_SendByte(GT9XXX_I2C_WRITE);
    result = CTIIC_WaitAck();
    if (0U != result)
    {
        CTIIC_Stop();
        return result;
    }

    CTIIC_SendByte((uint8_t)(address >> 8U));
    result = CTIIC_WaitAck();
    if (0U != result)
    {
        CTIIC_Stop();
        return result;
    }

    CTIIC_SendByte((uint8_t)(address & 0xFFU));
    result = CTIIC_WaitAck();
    if (0U != result)
    {
        CTIIC_Stop();
        return result;
    }

    for (uint8_t index = 0U; index < length; index++)
    {
        CTIIC_SendByte(p_data[index]);
        result = CTIIC_WaitAck();
        if (0U != result)
        {
            break;
        }
    }

    CTIIC_Stop();
    return result;
}

/**
 * @brief Read consecutive bytes from a controller register.
 * @param[in]  address : Register address.
 * @param[out] p_data  : Output buffer with at least length bytes.
 * @param[in]  length  : Number of bytes to read.
 * @note An ACK timeout leaves the polling read sequence in progress.
 */
static void GT9xxx_ReadRegister(
                              uint16_t                                  address,
                              uint8_t *                                  p_data,
                              uint8_t                                    length
                                                                               )
{
    CTIIC_Start();
    CTIIC_SendByte(GT9XXX_I2C_WRITE);
    (void)CTIIC_WaitAck();
    CTIIC_SendByte((uint8_t)(address >> 8U));
    (void)CTIIC_WaitAck();
    CTIIC_SendByte((uint8_t)(address & 0xFFU));
    (void)CTIIC_WaitAck();

    CTIIC_Start();
    CTIIC_SendByte(GT9XXX_I2C_READ);
    (void)CTIIC_WaitAck();
    for (uint8_t index = 0U; index < length; index++)
    {
        p_data[index] = CTIIC_ReadByte(index == (length - 1U) ? 0U : 1U);
    }

    CTIIC_Stop();
}

/**
 * @brief Reset and identify a supported GT9xxx controller.
 * @retval 0 The product ID is supported.
 * @retval 1 The product ID is unrecognized.
 */
uint8_t GT9xxx_Init(void)
{
    GPIO_InitTypeDef gpio_config = {0};
    uint8_t product_id[5U]       = {0U};
    uint8_t command              = 0U;

    /***** 1. Configure GPIO and reset the controller *****/
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Configure RESET as output and INT as input. */
    gpio_config.Pin   = GT9XXX_RESET_PIN;
    gpio_config.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio_config.Pull  = GPIO_PULLUP;
    gpio_config.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(GT9XXX_RESET_PORT, &gpio_config);

    gpio_config.Pin  = GT9XXX_INT_PIN;
    gpio_config.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GT9XXX_INT_PORT, &gpio_config);

    CTIIC_Init();
    GT9XXX_WRITE_RESET(0U);
    Delay_Ms(30U);
    GT9XXX_WRITE_RESET(1U);
    Delay_Ms(30U);

    /* Leave the interrupt input floating after reset. */
    gpio_config.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GT9XXX_INT_PORT, &gpio_config);
    Delay_Ms(100U);

    /*** 2. Identify the controller and its point count ***/
    GT9xxx_ReadRegister(GT9XXX_PRODUCT_ID_REG, product_id, 4U);
    product_id[4U] = 0U;
    const char * const p_product_id = (const char *)product_id;

    printf("CTP ID:%s\r\n", p_product_id);

    sg_gt9xxx_max_points = GT9XXX_DEFAULT_POINTS;
    if (0 != strcmp(p_product_id, "911") &&
        0 != strcmp(p_product_id, "9147") &&
        0 != strcmp(p_product_id, "1158") &&
        0 != strcmp(p_product_id, "9271") &&
        0 != strcmp(p_product_id, "967"))
    {
        return 1U;
    }

    if (0 == strcmp(p_product_id, "9271"))
    {
        sg_gt9xxx_max_points = TOUCH_POINT_CAPACITY;
    }

    /********** 3. Complete the controller reset **********/
    /* The recognized product ID determines the initialization result. */
    command = 0x02U;
    (void)GT9xxx_WriteRegister(GT9XXX_CONTROL_REG, &command, 1U);
    Delay_Ms(10U);

    command = 0x00U;
    (void)GT9xxx_WriteRegister(GT9XXX_CONTROL_REG, &command, 1U);
    return 0U;
}

/**
 * @brief Poll the controller and update the shared touch coordinates.
 * @param[in] mode : Reserved scan mode.
 * @retval 0 No press is reported by this poll.
 * @retval 1 A press is active after polling.
 */
uint8_t GT9xxx_Scan(uint8_t mode)
{
    static uint8_t s_poll_counter = 0U;
    uint8_t controller_status = 0U;

    (void)mode;

    /************** 1. Read the touch status **************/
    s_poll_counter++;
    if (!((0U == (s_poll_counter % 10U)) || s_poll_counter < 10U))
    {
        return 0U;
    }

    GT9xxx_ReadRegister(GT9XXX_TOUCH_STATUS_REG, &controller_status, 1U);
    const uint8_t point_count = controller_status & 0x0FU;

    /************* 2. Decode the touch report *************/
    if (0U != (controller_status & 0x80U) &&
        point_count <= sg_gt9xxx_max_points)
    {
        const uint8_t clear_status = 0U;
        (void)GT9xxx_WriteRegister(GT9XXX_TOUCH_STATUS_REG, &clear_status, 1U);

        if (0U == point_count)
        {
            /* A ready report with no contacts ends every active stroke. */
            g_touch_device.status = 0U;
            for (uint8_t slot = 0U; slot < TOUCH_POINT_CAPACITY; slot++)
            {
                g_touch_device.x[slot] = TOUCH_COORDINATE_INVALID;
                g_touch_device.y[slot] = TOUCH_COORDINATE_INVALID;
            }
        }
        else
        {
            const uint16_t inactive_mask = (uint16_t)(0xFFFFU << point_count);
            const uint16_t previous_status = g_touch_device.status;
            const uint8_t last_slot = sg_gt9xxx_max_points - 1U;

            g_touch_device.status = (uint16_t)(~inactive_mask) |
                                    TOUCH_STATUS_PRESSED | TOUCH_STATUS_VALID;

            /* Save the previous first point in the final controller slot. */
            g_touch_device.x[last_slot] = g_touch_device.x[0U];
            g_touch_device.y[last_slot] = g_touch_device.y[0U];

            for (uint8_t slot = 0U; slot < sg_gt9xxx_max_points; slot++)
            {
                if (0U != (g_touch_device.status & (1U << slot)))
                {
                    uint8_t data[4U] = {0U};
                    GT9xxx_ReadRegister(sg_gt9xxx_point_registers[slot],
                                        data, 4U);

                    const uint16_t raw_x = (uint16_t)((data[3U] << 8U) |
                                                       data[2U]);
                    const uint16_t raw_y = (uint16_t)((data[1U] << 8U) |
                                                       data[0U]);

                    /* These panels use the opposite axis mapping. */
                    if (0x5510U == g_lcd_device.id ||
                        0x5310U == g_lcd_device.id ||
                        0x7796U == g_lcd_device.id ||
                        0x7789U == g_lcd_device.id ||
                        0x9806U == g_lcd_device.id)
                    {
                        if (0U != (g_touch_device.touch_type &
                                   TOUCH_TYPE_LANDSCAPE))
                        {
                            g_touch_device.x[slot] =
                                (uint16_t)(g_lcd_device.width - raw_x);
                            g_touch_device.y[slot] = raw_y;
                        }
                        else
                        {
                            g_touch_device.x[slot] = raw_y;
                            g_touch_device.y[slot] = raw_x;
                        }
                    }
                    else
                    {
                        if (0U != (g_touch_device.touch_type &
                                   TOUCH_TYPE_LANDSCAPE))
                        {
                            g_touch_device.x[slot] = raw_y;
                            g_touch_device.y[slot] = raw_x;
                        }
                        else
                        {
                            g_touch_device.x[slot] =
                                (uint16_t)(g_lcd_device.width - raw_x);
                            g_touch_device.y[slot] = raw_y;
                        }
                    }
                }
            }

            /**** 2.1. Check point ****/
            if (g_touch_device.x[0U] > g_lcd_device.width ||
                g_touch_device.y[0U] > g_lcd_device.height)
            {
                if (point_count > 1U)
                {
                    g_touch_device.x[0U] = g_touch_device.x[1U];
                    g_touch_device.y[0U] = g_touch_device.y[1U];
                    s_poll_counter = 0U;
                }
                else
                {
                    g_touch_device.x[0U] = g_touch_device.x[last_slot];
                    g_touch_device.y[0U] = g_touch_device.y[last_slot];
                    g_touch_device.status = previous_status;
                }
            }
            else
            {
                s_poll_counter = 0U;
            }
        }
    }

    if (s_poll_counter > 240U)
    {
        s_poll_counter = 10U;
    }

    return (0U != (g_touch_device.status & TOUCH_STATUS_PRESSED)) ? 1U : 0U;
}

/**************************** Function Definitions ****************************/
