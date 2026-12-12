/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 * SPDX-License-Identifier: MIT
 *
 * @file app.h
 *
 * @par dependencies
 * - None.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the CM7 JSON experiment entry point.
 *
 * Processing flow:
 *
 * Initialize USART1 and call App_RunJsonDemo once after startup.
 * Check the returned status to detect a failed demo.
 *
 * @version v1.0 2026-12-12
 *
 * @note The input is a built-in sample.
 *
 ******************************************************************************/

#ifndef __APP_H__
#define __APP_H__

/************************************ Types ***********************************/

typedef enum app_json_demo_status
{
    APP_JSON_DEMO_OK           =  0,  /* Reply transmitted.                   */
    APP_JSON_DEMO_INPUT_ERROR  = -1,  /* Invalid sample or field types.       */
    APP_JSON_DEMO_REPLY_ERROR  = -2,  /* Reply construction failed.           */
    APP_JSON_DEMO_OUTPUT_ERROR = -3,  /* Reply serialization failed.          */
    APP_JSON_DEMO_UART_ERROR   = -4,  /* USART1 transmission failed.          */
} app_json_demo_status_t;  /* JSON experiment result */

/************************************ Types ***********************************/

/********************************** Declaring *********************************/

/**
 * @brief Run the JSON demo and send its reply through USART1.
 * @return app_json_demo_status_t : Result of the demo.
 * @retval APP_JSON_DEMO_OK           Reply transmitted.
 * @retval APP_JSON_DEMO_INPUT_ERROR  Sample parsing or field check failed.
 * @retval APP_JSON_DEMO_REPLY_ERROR  Reply construction failed.
 * @retval APP_JSON_DEMO_OUTPUT_ERROR Reply serialization failed.
 * @retval APP_JSON_DEMO_UART_ERROR   USART1 transmission failed.
 * @note Call from CM7 after initializing USART1.
 */
app_json_demo_status_t App_RunJsonDemo(void);

/********************************** Declaring *********************************/

#endif  /* __APP_H__ */
