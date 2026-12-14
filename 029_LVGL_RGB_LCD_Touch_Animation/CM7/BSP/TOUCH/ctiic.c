/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file ctiic.c
 *
 * @par dependencies
 * - ctiic.h
 * - stm32h7xx_hal.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Implements software I2C for the touch controllers.
 *
 * Processing flow:
 *
 * Configure SCL as push-pull and SDA as open-drain.
 * Drive and sample the lines using SysTick for the bus delays.
 * Exchange bytes and acknowledge or end the transfer.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "ctiic.h"                /* Module header                            */

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define CTIIC_SCL_PORT        GPIOB
#define CTIIC_SCL_PIN        (GPIO_PIN_10)
#define CTIIC_SDA_PORT        GPIOB
#define CTIIC_SDA_PIN        (GPIO_PIN_11)
#define CTIIC_STEP_US        (2U)
#define CTIIC_ACK_WAIT_LIMIT (250U)

#define CTIIC_WRITE_SCL(level)                                                 \
    HAL_GPIO_WritePin(CTIIC_SCL_PORT, CTIIC_SCL_PIN,                           \
                      (0U != (level)) ? GPIO_PIN_SET : GPIO_PIN_RESET)

#define CTIIC_WRITE_SDA(level)                                                 \
    HAL_GPIO_WritePin(CTIIC_SDA_PORT, CTIIC_SDA_PIN,                           \
                      (0U != (level)) ? GPIO_PIN_SET : GPIO_PIN_RESET)

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/** @brief Hold the current bus state for one software I2C timing step. */
static void CTIIC_Delay(void)
{
    const uint32_t reload = SysTick->LOAD;
    const uint32_t delay_ticks = CTIIC_STEP_US * (SystemCoreClock / 1000000U);
    uint32_t previous_tick = SysTick->VAL;
    uint32_t elapsed_ticks = 0U;

    while (elapsed_ticks < delay_ticks)
    {
        const uint32_t current_tick = SysTick->VAL;

        if (previous_tick != current_tick)
        {
            if (current_tick < previous_tick)
            {
                elapsed_ticks += previous_tick - current_tick;
            }
            else
            {
                elapsed_ticks += reload - current_tick + previous_tick;
            }

            previous_tick = current_tick;
        }
    }
}

/** @brief Configure the touch I2C GPIO lines and leave the bus idle. */
void CTIIC_Init(void)
{
    GPIO_InitTypeDef gpio_config = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Drive the clock continuously from the MCU. */
    gpio_config.Pin   = CTIIC_SCL_PIN;
    gpio_config.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio_config.Pull  = GPIO_PULLUP;
    gpio_config.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(CTIIC_SCL_PORT, &gpio_config);

    /* Writing a high level releases the open-drain data line. */
    gpio_config.Pin  = CTIIC_SDA_PIN;
    gpio_config.Mode = GPIO_MODE_OUTPUT_OD;
    HAL_GPIO_Init(CTIIC_SDA_PORT, &gpio_config);

    CTIIC_Stop();
}

/** @brief Generate an I2C start or repeated-start condition. */
void CTIIC_Start(void)
{
    CTIIC_WRITE_SDA(1U);
    CTIIC_WRITE_SCL(1U);
    CTIIC_Delay();

    /* Pull SDA low while SCL is high, then hold SCL low. */
    CTIIC_WRITE_SDA(0U);
    CTIIC_Delay();
    CTIIC_WRITE_SCL(0U);
    CTIIC_Delay();
}

/** @brief Generate an I2C stop condition. */
void CTIIC_Stop(void)
{
    /* Release SDA after raising SCL. */
    CTIIC_WRITE_SDA(0U);
    CTIIC_Delay();
    CTIIC_WRITE_SCL(1U);
    CTIIC_Delay();
    CTIIC_WRITE_SDA(1U);
    CTIIC_Delay();
}

/**
 * @brief Wait for the controller to acknowledge a transmitted byte.
 * @retval 0 The controller acknowledged.
 * @retval 1 The wait timed out and a stop condition was issued.
 */
uint8_t CTIIC_WaitAck(void)
{
    uint16_t wait_count = 0U;

    /************ 1. Release SDA and raise SCL ************/
    CTIIC_WRITE_SDA(1U);
    CTIIC_Delay();
    CTIIC_WRITE_SCL(1U);
    CTIIC_Delay();

    /***** 2. Wait for the controller to pull SDA low *****/
    while (GPIO_PIN_RESET != HAL_GPIO_ReadPin(CTIIC_SDA_PORT, CTIIC_SDA_PIN))
    {
        wait_count++;
        if (wait_count > CTIIC_ACK_WAIT_LIMIT)
        {
            CTIIC_Stop();
            return 1U;
        }

        CTIIC_Delay();
    }

    CTIIC_WRITE_SCL(0U);
    CTIIC_Delay();
    return 0U;
}

/** @brief Acknowledge a received byte to request more data. */
void CTIIC_Ack(void)
{
    CTIIC_WRITE_SDA(0U);
    CTIIC_Delay();
    CTIIC_WRITE_SCL(1U);
    CTIIC_Delay();
    CTIIC_WRITE_SCL(0U);
    CTIIC_Delay();
    CTIIC_WRITE_SDA(1U);
    CTIIC_Delay();
}

/** @brief End byte reception with a negative acknowledgement. */
void CTIIC_Nack(void)
{
    CTIIC_WRITE_SDA(1U);
    CTIIC_Delay();
    CTIIC_WRITE_SCL(1U);
    CTIIC_Delay();
    CTIIC_WRITE_SCL(0U);
    CTIIC_Delay();
}

/**
 * @brief Transmit a byte, most significant bit first.
 * @param[in] data : Byte to transmit.
 */
void CTIIC_SendByte(uint8_t data)
{
    for (uint8_t bit = 0U; bit < 8U; bit++)
    {
        CTIIC_WRITE_SDA(data & 0x80U);
        CTIIC_Delay();
        CTIIC_WRITE_SCL(1U);
        CTIIC_Delay();
        CTIIC_WRITE_SCL(0U);
        CTIIC_Delay();
        data <<= 1U;
    }

    /* Release SDA for the acknowledgement bit. */
    CTIIC_WRITE_SDA(1U);
}

/**
 * @brief Receive a byte and signal whether another byte is expected.
 * @param[in] ack : Nonzero to acknowledge or zero to end reception.
 * @return Byte sampled from the bus.
 */
uint8_t CTIIC_ReadByte(uint8_t ack)
{
    uint8_t data = 0U;

    for (uint8_t bit = 0U; bit < 8U; bit++)
    {
        data <<= 1U;
        CTIIC_WRITE_SCL(1U);
        CTIIC_Delay();
        if (GPIO_PIN_RESET != HAL_GPIO_ReadPin(CTIIC_SDA_PORT, CTIIC_SDA_PIN))
        {
            data |= 1U;
        }

        CTIIC_WRITE_SCL(0U);
        CTIIC_Delay();
    }

    if (0U != ack)
    {
        CTIIC_Ack();
    }
    else
    {
        CTIIC_Nack();
    }

    return data;
}

/**************************** Function Definitions ****************************/
