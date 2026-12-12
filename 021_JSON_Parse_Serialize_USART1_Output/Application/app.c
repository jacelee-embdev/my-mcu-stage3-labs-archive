/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 * SPDX-License-Identifier: MIT
 *
 * @file app.c
 *
 * @par dependencies
 * - app.h
 * - stddef.h
 * - stdint.h
 * - cjson.h
 * - usart.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Runs the JSON experiment and sends its reply over USART1.
 *
 * Processing flow:
 *
 * Parse the sample, validate its fields, and create the reply.
 * Serialize the reply, transmit it, and release both JSON trees.
 *
 * @version v1.0 2026-12-12
 *
 * @note Initialize USART1 before running the demo from CM7.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "app.h"                   /* Module header                           */

#include <stddef.h>                /* C standard library                      */
#include <stdint.h>

#include "cjson.h"                 /* Middleware                              */

#include "usart.h"                 /* CubeMX peripheral interface             */

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define APP_JSON_TX_BUFFER_BYTES (256U)     /* Reply buffer capacity.         */
#define APP_JSON_LINE_END_BYTES  (2U)       /* Bytes in CRLF.                 */
#define APP_JSON_UART_TIMEOUT_MS (1000U)    /* Blocking UART timeout.         */

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Attach a newly allocated item to the reply object.
 * @param[in,out] p_reply : Valid JSON reply object.
 * @param[in]     p_key   : Nonempty, null-terminated field name.
 * @param[in,out] p_item  : Newly allocated item, or NULL on allocation failure.
 * @retval 0  Field attached to the reply.
 * @retval -1 Invalid argument or allocation failure.
 * @note The function consumes the item on every path.
 */
static int App_AttachJsonField(
    cjson_t * const                                                     p_reply,
    const char * const                                                    p_key,
    cjson_t * const                                                      p_item
                                                                               )
{
    if (NULL == p_item)
    {
        return -1;
    }

    if ((0 == cjson_is_object(p_reply)) ||
        (NULL == p_key) || ('\0' == p_key[0]))
    {
        cjson_delete(p_item);
        return -1;
    }

    /* The reply owns the item as soon as it is linked. */
    cjson_add_item_to_object(p_reply, p_key, p_item);
    if (NULL == p_item->string)
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Parse the sample, build the reply, and send one line over USART1.
 * @return app_json_demo_status_t : Result of the demo.
 */
app_json_demo_status_t App_RunJsonDemo(void)
{
    static const char s_sample[] =
        "{\"device\":\"STM32H7\",\"temp\":36.5,\"online\":true}";

    char tx_buffer[APP_JSON_TX_BUFFER_BYTES] = {0};

    size_t                 length =               0U;
    app_json_demo_status_t result = APP_JSON_DEMO_OK;

    cjson_t *p_root  = NULL;
    cjson_t *p_reply = NULL;

    /******************* 1. Parse sample ******************/
    p_root = cjson_parse(s_sample);
    if (NULL == p_root)
    {
        return APP_JSON_DEMO_INPUT_ERROR;
    }

    const cjson_t * const p_device = cjson_get_object_item(p_root, "device");
    const cjson_t * const p_temp   =   cjson_get_object_item(p_root, "temp");
    const cjson_t * const p_online = cjson_get_object_item(p_root, "online");

    if ((0 == cjson_is_string(p_device)) || (NULL == p_device->valuestring) ||
        (0 == cjson_is_number(p_temp)) || (0 == cjson_is_bool(p_online)))
    {
        result = APP_JSON_DEMO_INPUT_ERROR;
        goto cleanup;
    }

    /******************* 2. Build reply *******************/
    const int online = cjson_is_true(p_online);

    p_reply = cjson_create_object();
    if ((NULL == p_reply) ||
        (0 != App_AttachJsonField(p_reply, "status",
                                 cjson_create_string("ok"))) ||
        (0 != App_AttachJsonField(p_reply, "echo_device",
                                 cjson_create_string(p_device->valuestring))) ||
        (0 != App_AttachJsonField(p_reply, "echo_temp",
                                 cjson_create_number(p_temp->valuedouble))) ||
        (0 != App_AttachJsonField(p_reply, "echo_online",
                                 cjson_create_bool(online))))
    {
        result = APP_JSON_DEMO_REPLY_ERROR;
        goto cleanup;
    }

    /**************** 3. Serialize and send ***************/
    const size_t json_capacity = sizeof(tx_buffer) - APP_JSON_LINE_END_BYTES;

    length = cjson_print_buffered(p_reply, tx_buffer, json_capacity, 0);
    if ((0U == length) || (length >= json_capacity))
    {
        result = APP_JSON_DEMO_OUTPUT_ERROR;
        goto cleanup;
    }

    tx_buffer[length]      = '\r';
    tx_buffer[length + 1U] = '\n';

    const HAL_StatusTypeDef uart_status =
        HAL_UART_Transmit(&huart1, (const uint8_t *)tx_buffer,
                          (uint16_t)(length + APP_JSON_LINE_END_BYTES),
                          APP_JSON_UART_TIMEOUT_MS);
    if (HAL_OK != uart_status)
    {
        result = APP_JSON_DEMO_UART_ERROR;
    }

    /**************** 4. Release JSON trees ***************/
cleanup:
    cjson_delete(p_reply);
    cjson_delete(p_root);

    return result;
}

/**************************** Function Definitions ****************************/
