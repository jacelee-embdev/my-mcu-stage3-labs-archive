/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file bsp_cache.h
 *
 * @par dependencies
 * - None.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the Cortex-M7 cache control entry point.
 *
 * Processing flow:
 *
 * Configure the MPU, then call Cache_Enable().
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __BSP_CACHE_H__
#define __BSP_CACHE_H__

/********************************* Declaring **********************************/

/**
 * @brief Enable the Cortex-M7 instruction and data caches.
 *
 * Enables I-Cache and D-Cache, then sets the force write-through bit.
 * @note Apply the intended MPU attributes before enabling the caches.
 */
void Cache_Enable(void);

/********************************* Declaring **********************************/

#endif  /* __BSP_CACHE_H__ */
