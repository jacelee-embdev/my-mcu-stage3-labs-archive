/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file bsp_cache.c
 *
 * @par dependencies
 * - bsp_cache.h
 * - stm32h7xx.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Enables the Cortex-M7 instruction and data caches.
 *
 * Processing flow:
 *
 * Enable both caches, then set the force write-through bit.
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "bsp_cache.h"          /* Module header                              */

#include "stm32h7xx.h"          /* MCU SDK / CMSIS                            */

/********************************** Includes **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Enable the Cortex-M7 instruction and data caches.
 *
 * Enables I-Cache and D-Cache, then sets the force write-through bit.
 * @note Apply the intended MPU attributes before enabling the caches.
 */
void Cache_Enable(void)
{
    SCB_EnableICache();
    SCB_EnableDCache();
    SCB->CACR |= SCB_CACR_FORCEWT_Msk;
}

/**************************** Function Definitions ****************************/
