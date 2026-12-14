/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 * SPDX-License-Identifier: MIT
 *
 * @file bsp_can.h
 *
 * @par dependencies
 * - No external headers required.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declare the CM4 FDCAN2 responder interface.
 *
 * Processing flow:
 *
 * Check each request and echo its eight bytes under the reply ID.
 * Leave all logging and transmission in the main loop.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces! Use only from the foreground.
 *
 ******************************************************************************/

#ifndef __CM4_BSP_CAN_H__
#define __CM4_BSP_CAN_H__

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

/********************************* Declaring **********************************/

/**
 * @brief Start the FDCAN2 responder after CubeMX initialization.
 * @return Zero on success or a negative link setup error.
 * @note Call once before entering the main loop.
 */
int BSP_CAN_Init(void);

/**
 * @brief Service the responder and report results over USART1.
 * @note Call repeatedly without a blocking delay.
 */
void BSP_CAN_Process(void);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __CM4_BSP_CAN_H__ */
