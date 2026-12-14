/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file mpu.h
 *
 * @par dependencies
 * - None.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the BSP MPU configuration entry point.
 *
 * Processing flow:
 *
 * Call MPU_ConfigureRegions() when the BSP owns the MPU configuration.
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __MPU_H__
#define __MPU_H__

/********************************* Declaring **********************************/

/**
 * @brief Apply the BSP memory map to the Cortex-M7 MPU.
 *
 * Configures the internal RAM and the external memory regions in table order.
 * @note Use this entry when the BSP owns the MPU configuration.
 */
void MPU_ConfigureRegions(void);

/********************************* Declaring **********************************/

#endif  /* __MPU_H__ */
