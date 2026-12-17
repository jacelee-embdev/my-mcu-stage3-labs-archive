/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file bootloader.c
 *
 * @par dependencies
 * - bootloader.h
 * - stdint.h
 * - stdio.h
 * - stm32h7xx_hal.h
 * - usart.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Transfers control from the CM7 Bootloader to the CM7 APP.
 *
 * Processing flow:
 *
 * Check the initial stack pointer and reset vector in Bank 1.
 * Release USART1 and switch back to the internal clock while SysTick runs.
 * Disable CM7 interrupt sources, clear pending requests, and disable the MPU.
 * Select the APP vector table and stack before branching to Reset_Handler.
 *
 * @version v1.0 2026-12-17
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "bootloader.h"           /* Module header                            */

#include <stdint.h>               /* C standard library                       */
#include <stdio.h>

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

#include "usart.h"                /* USART1 interface                         */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define BOOTLOADER_VECTOR_BYTES (0x298U)        /* CM7 .isr_vector size.      */

/********************************** Defines ***********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Check whether the CM7 APP vectors describe a valid entry point.
 *
 * @param[in] msp          : Initial stack pointer from vector table word 0.
 * @param[in] reset_vector : Thumb reset address from vector table word 1.
 *
 * @return int : Vector validation result.
 * @retval  0 Both vectors meet the CM7 APP layout requirements.
 * @retval -1 The stack pointer or reset vector is invalid.
 *
 * @note These checks do not verify the integrity of the APP image.
 */
static int Bootloader_CheckApp(uint32_t msp, uint32_t reset_vector)
{
    const uint32_t entry = reset_vector & ~1U;

    /******** 1. Check stack bounds and alignment *********/
    /* The descending stack may start at the DTCM upper bound. */
    if ((msp <= BOOTLOADER_DTCM_BASE) ||
        (msp > (BOOTLOADER_DTCM_BASE + BOOTLOADER_DTCM_SIZE_BYTES)) ||
        (0U != (msp & 7U)))
    {
        return -1;
    }

    /******* 2. Check the Thumb bit and code range ********/
    /* Exclude the vector table and use the untagged address for bounds. */
    if ((0U == (reset_vector & 1U)) ||
        (entry < (BOOTLOADER_APP_BASE + BOOTLOADER_VECTOR_BYTES)) ||
        (entry >= (BOOTLOADER_APP_BASE + BOOTLOADER_APP_SIZE_BYTES)))
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Release CM7 resources while CM4 waits for the APP.
 *
 * Processing steps:
 * 1. Shut down USART1 and reset the clock tree with SysTick running.
 * 2. Stop SysTick, disable external interrupts, and clear pending requests.
 * 3. Disable active caches and the MPU before changing the vector table.
 *
 * @return int : Shutdown result.
 * @retval  0 CM7 is ready to switch to the APP with interrupts masked.
 * @retval -1 USART1 or RCC deinitialization failed.
 *
 * @note Avoid a global peripheral reset to preserve CM4's HSEM state.
 */
static int Bootloader_DeInit(void)
{
    /* ICTR encodes the number of 32-interrupt groups minus one. */
    const uint32_t groups = (SCnSCB->ICTR & SCnSCB_ICTR_INTLINESNUM_Msk) + 1U;

    /********* 1. Release USART1 and reset clocks *********/
    /* HAL clock timeouts still need SysTick here. */
    if (HAL_OK != HAL_UART_DeInit(&huart1))
    {
        return -1;
    }

    if (HAL_OK != HAL_RCC_DeInit())
    {
        return -1;
    }

    /******** 2. Stop the tick and mask interrupts ********/
    __disable_irq();

    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL  = 0U;

    for (uint32_t i = 0U; i < groups; ++i)
    {
        NVIC->ICER[i] = UINT32_MAX;
        NVIC->ICPR[i] = UINT32_MAX;
    }

    /* SysTick and PendSV have separate pending bits outside the NVIC. */
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

    /*********** 3. Disable caches and the MPU ************/
    if (0U != (SCB->CCR & SCB_CCR_DC_Msk))
    {
        SCB_DisableDCache();
    }

    if (0U != (SCB->CCR & SCB_CCR_IC_Msk))
    {
        SCB_DisableICache();
    }

    HAL_MPU_Disable();

    __DSB();
    __ISB();

    return 0;
}

/**
 * @brief Validate the CM7 APP and branch to its reset handler.
 *
 * Processing steps:
 * 1. Read the initial MSP and reset vector from the APP vector table.
 * 2. Check both values before releasing any Bootloader resources.
 * 3. Shut down USART1, reset the clocks, and mask interrupts.
 * 4. Set VTOR and MSP, enable interrupts, and branch to the APP.
 *
 * @return bootloader_status_t : Failure reason. Success never returns.
 * @retval BOOTLOADER_ERROR_VECTOR The APP vectors failed validation.
 * @retval BOOTLOADER_ERROR_DEINIT USART1 or clock shutdown failed.
 *
 * @note Call from CM7 main with the HAL tick running and interrupts enabled.
 *       USART1 may already be disabled if shutdown fails.
 *       The CM7 APP is responsible for waking CM4.
 */
bootloader_status_t Bootloader_JumpToApp(void)
{
    /************ 1. Read the CM7 APP vectors *************/
    const volatile uint32_t * const p_vectors =
        (const volatile uint32_t *)BOOTLOADER_APP_BASE;

    const uint32_t msp          = p_vectors[0];
    const uint32_t reset_vector = p_vectors[1];

    /******* 2. Validate before releasing resources *******/
    if (0 != Bootloader_CheckApp(msp, reset_vector))
    {
        return BOOTLOADER_ERROR_VECTOR;
    }

    /* Flush stdout before Bootloader_DeInit disables USART1. */
    printf("[Bootloader] Vectors OK. Jumping to CM7 APP...\r\n");
    fflush(stdout);

    if (0 != Bootloader_DeInit())
    {
        return BOOTLOADER_ERROR_DEINIT;
    }

    /*********** 3. Select the APP vector table ***********/
    SCB->VTOR = BOOTLOADER_APP_BASE;

    __DSB();
    __ISB();

    /********* 4. Switch stacks and enter the APP *********/
    /* Keep all three instructions together to avoid using the old stack.
     * SysTick and external IRQs are disabled before PRIMASK is cleared.
     * BX uses the original reset vector with its Thumb bit intact.
     */
    __asm volatile (
        "msr msp, %0  \n"
        "cpsie i      \n"
        "bx %1        \n"
        :
        : "r" (msp), "r" (reset_vector)
        : "memory"
    );

    __builtin_unreachable();
}

/**************************** Function Definitions ****************************/
