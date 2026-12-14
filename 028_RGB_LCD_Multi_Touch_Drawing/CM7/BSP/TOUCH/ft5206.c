/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file ft5206.c
 *
 * @par dependencies
 * - ft5206.h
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
 * @brief Implements the FT5206 and FT5426 capacitive touch driver.
 *
 * Processing flow:
 *
 * Reset the controller and configure its sensitivity and active period.
 * Check the reported version and poll the contact registers.
 * Map accepted contacts into LCD coordinates.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "ft5206.h"               /* Module header                            */

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

#include "bsp_delay.h"            /* User modules                             */
#include "ctiic.h"
#include "lcd.h"
#include "touch.h"

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define FT5206_RESET_PORT             GPIOB
#define FT5206_RESET_PIN              (GPIO_PIN_12)
#define FT5206_INT_PORT               GPIOB
#define FT5206_INT_PIN                (GPIO_PIN_5)

#define FT5206_WRITE_RESET(level)                                              \
    HAL_GPIO_WritePin(FT5206_RESET_PORT, FT5206_RESET_PIN,                     \
                      (0U != (level)) ? GPIO_PIN_SET : GPIO_PIN_RESET)

#define FT5206_I2C_WRITE              (0x70U)
#define FT5206_I2C_READ               (0x71U)
#define FT5206_DEVICE_MODE_REG        (0x00U)
#define FT5206_FINGER_COUNT_REG       (0x02U)
#define FT5206_POINT_1_REG            (0x03U)
#define FT5206_POINT_2_REG            (0x09U)
#define FT5206_POINT_3_REG            (0x0FU)
#define FT5206_POINT_4_REG            (0x15U)
#define FT5206_POINT_5_REG            (0x1BU)
#define FT5206_VERSION_REG            (0xA1U)
#define FT5206_GROUP_MODE_REG         (0xA4U)
#define FT5206_GROUP_THRESHOLD_REG    (0x80U)
#define FT5206_ACTIVE_PERIOD_REG      (0x88U)
#define FT5206_MAX_POINTS             (5U)

static const uint16_t sg_ft5206_point_registers[FT5206_MAX_POINTS] =
{
    FT5206_POINT_1_REG, FT5206_POINT_2_REG, FT5206_POINT_3_REG,
    FT5206_POINT_4_REG, FT5206_POINT_5_REG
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
static uint8_t FT5206_WriteRegister(
                              uint16_t                                  address,
                              const uint8_t *                            p_data,
                              uint8_t                                    length
                                                                               )
{
    uint8_t result = 0U;

    CTIIC_Start();
    CTIIC_SendByte(FT5206_I2C_WRITE);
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
static void FT5206_ReadRegister(
                              uint16_t                                  address,
                              uint8_t *                                  p_data,
                              uint8_t                                    length
                                                                               )
{
    CTIIC_Start();
    CTIIC_SendByte(FT5206_I2C_WRITE);
    (void)CTIIC_WaitAck();
    CTIIC_SendByte((uint8_t)(address & 0xFFU));
    (void)CTIIC_WaitAck();

    CTIIC_Start();
    CTIIC_SendByte(FT5206_I2C_READ);
    (void)CTIIC_WaitAck();
    for (uint8_t index = 0U; index < length; index++)
    {
        p_data[index] = CTIIC_ReadByte(index == (length - 1U) ? 0U : 1U);
    }

    CTIIC_Stop();
}

/**
 * @brief Reset, configure, and identify the FT5206 or FT5426.
 * @retval 0 The version bytes match an accepted controller pattern.
 * @retval 1 The version bytes do not match an accepted pattern.
 */
uint8_t FT5206_Init(void)
{
    GPIO_InitTypeDef gpio_config = {0};
    uint8_t config_or_version[2U] = {0U};

    /***** 1. Configure GPIO and reset the controller *****/

    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Drive RESET and sample interrupt state through GPIO. */
    gpio_config.Pin   = FT5206_RESET_PIN;
    gpio_config.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio_config.Pull  = GPIO_PULLUP;
    gpio_config.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(FT5206_RESET_PORT, &gpio_config);

    gpio_config.Pin  = FT5206_INT_PIN;
    gpio_config.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(FT5206_INT_PORT, &gpio_config);

    CTIIC_Init();

    FT5206_WRITE_RESET(0U);
    Delay_Ms(20U);
    FT5206_WRITE_RESET(1U);
    Delay_Ms(50U);

    /****** 2. Configure and identify the controller ******/
    /* Initialization uses the version bytes to decide success. */
    config_or_version[0U] = 0U;
    (void)FT5206_WriteRegister(FT5206_DEVICE_MODE_REG, config_or_version, 1U);
    (void)FT5206_WriteRegister(FT5206_GROUP_MODE_REG, config_or_version, 1U);

    config_or_version[0U] = 22U;
    (void)FT5206_WriteRegister(FT5206_GROUP_THRESHOLD_REG,
                              config_or_version, 1U);
    config_or_version[0U] = 12U;
    (void)FT5206_WriteRegister(FT5206_ACTIVE_PERIOD_REG, config_or_version, 1U);

    FT5206_ReadRegister(FT5206_VERSION_REG, config_or_version, 2U);
    const uint8_t version_high = config_or_version[0U];
    const uint8_t version_low  = config_or_version[1U];

    if ((0x30U == version_high && 0x03U == version_low) ||
        0x01U == version_low || 0x02U == version_low ||
        (0x00U == version_high && 0x00U == version_low))
    {
        return 0U;
    }

    return 1U;
}

/**
 * @brief Poll the controller and update the shared touch coordinates.
 * @param[in] mode : Reserved scan mode.
 * @retval 0 No valid point was reported by this call.
 * @retval 1 The first contact position is valid.
 */
uint8_t FT5206_Scan(uint8_t mode)
{
    static uint8_t s_poll_counter = 0U;
    uint8_t status = 0U;
    uint8_t data[4U] = {0U};
    uint8_t result = 0U;

    (void)mode;

    /*********** 1. Read the number of contacts ***********/
    s_poll_counter++;
    if (!((0U == (s_poll_counter % 10U)) || s_poll_counter < 10U))
    {
        return 0U;
    }

    FT5206_ReadRegister(FT5206_FINGER_COUNT_REG, &status, 1U);
    const uint8_t point_count = status & 0x0FU;

    /***** 2. Decode contacts or update release state *****/
    if (0U != point_count && point_count <= FT5206_MAX_POINTS)
    {
        const uint16_t inactive_mask = (uint16_t)(0xFFFFU << point_count);
        g_touch_device.status = (uint16_t)(~inactive_mask) |
                                TOUCH_STATUS_PRESSED | TOUCH_STATUS_VALID;
        Delay_Ms(4U);

        for (uint8_t slot = 0U; slot < FT5206_MAX_POINTS; slot++)
        {
            if (0U != (g_touch_device.status & (1U << slot)))
            {
                FT5206_ReadRegister(sg_ft5206_point_registers[slot], data, 4U);

                const uint16_t raw_x = ((data[0U] & 0x0FU) << 8U) | data[1U];
                const uint16_t raw_y = ((data[2U] & 0x0FU) << 8U) | data[3U];

                if (0U != (g_touch_device.touch_type & TOUCH_TYPE_LANDSCAPE))
                {
                    g_touch_device.y[slot] = raw_x;
                    g_touch_device.x[slot] = raw_y;
                }
                else
                {
                    g_touch_device.x[slot] = (uint16_t)(g_lcd_device.width -
                                                       raw_x);
                    g_touch_device.y[slot] = raw_y;
                }

                /* Accept contact events only. */
                if (0x80U != (data[0U] & 0xF0U))
                {
                    g_touch_device.x[slot] = 0U;
                    g_touch_device.y[slot] = 0U;
                }
            }
        }

        if (!(0U == g_touch_device.x[0U] && 0U == g_touch_device.y[0U]))
        {
            result = 1U;
        }

        s_poll_counter = 0U;
    }
    else
    {
        /* Clear all active slots on the first scan without valid contacts. */
        g_touch_device.status = 0U;
        for (uint8_t slot = 0U; slot < TOUCH_POINT_CAPACITY; slot++)
        {
            g_touch_device.x[slot] = TOUCH_COORDINATE_INVALID;
            g_touch_device.y[slot] = TOUCH_COORDINATE_INVALID;
        }
    }

    if (s_poll_counter > 240U)
    {
        s_poll_counter = 10U;
    }

    return result;
}

/**************************** Function Definitions ****************************/
