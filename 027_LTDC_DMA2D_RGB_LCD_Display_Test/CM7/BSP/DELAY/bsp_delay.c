/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file bsp_delay.c
 *
 * @par dependencies
 * - bsp_delay.h
 * - stm32h7xx_hal.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements blocking delay helpers for board support drivers.
 *
 * Processing flow:
 *
 * Forward millisecond requests to the HAL time base.
 * Compute the loop count from SystemCoreClock for microsecond requests.
 * Execute one NOP per loop iteration.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "bsp_delay.h"            /* Module header                            */

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

/********************************** Includes **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Block for a millisecond delay using the HAL time base.
 * @param[in] ms : Requested duration in milliseconds.
 */
void Delay_Ms(const uint32_t ms)
{
    HAL_Delay(ms);
}

/**
 * @brief Approximate a microsecond delay with a busy-wait loop.
 * @param[in] us : Requested duration in microseconds.
 * @note Loop timing depends on the core clock and generated instructions.
 */
void Delay_Us(const uint32_t us)
{
    uint32_t ticks = (SystemCoreClock / 1000000U) * us / 5U;

    while (ticks-- > 0U)
    {
        __NOP();
    }
}

/**************************** Function Definitions ****************************/
