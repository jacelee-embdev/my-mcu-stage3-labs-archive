/*******************************************************************************
 * Project copyright (c) 2026 Li Zhiqiu. See the project LICENSE.
 *
 * @file rs485.c
 *
 * @par dependencies
 * - rs485.h
 * - stddef.h
 * - string.h
 * - stm32h7xx_hal.h
 * - rs485_config.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements blocking half-duplex communication on two RS-485 ports.
 *
 * Processing flow:
 *
 * Initialize both direction GPIOs in receive mode.
 * Send and receive through the UART assigned to the selected port.
 *
 * @version v1.0 2026-12-13
 *
 * @note Initialize both UART peripherals before using the driver.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "rs485.h"                /* Module header                            */

#include <stddef.h>               /* C standard library                       */
#include <string.h>

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

#include "rs485_config.h"         /* User modules                             */

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define RS485_STRING_TIMEOUT_MS  (100U)        /* String transmit timeout.    */
#define RS485_FLUSH_TIMEOUT_MS   (1U)          /* Flush timeout per byte.     */

typedef struct rs485_port_config
{
    UART_HandleTypeDef            *p_uart;  /* UART assigned to the port.     */
    GPIO_TypeDef        *p_direction_port;  /* GPIO port for DE and RE.       */
    uint16_t                direction_pin;  /* Direction GPIO pin mask.       */
} rs485_port_config_t;  /* Hardware mapping for an RS-485 port */

static const rs485_port_config_t sg_port_config[RS485_PORT_COUNT] =
{
    [RS485_PORT_USART6] =
    {
        .p_uart           = &RS485_USART6_UART_HANDLE,
        .p_direction_port =  RS485_USART6_DIR_GPIO_PORT,
        .direction_pin    =  RS485_USART6_DIR_GPIO_PIN,
    },
    [RS485_PORT_LPUART1] =
    {
        .p_uart           = &RS485_LPUART1_UART_HANDLE,
        .p_direction_port =  RS485_LPUART1_DIR_GPIO_PORT,
        .direction_pin    =  RS485_LPUART1_DIR_GPIO_PIN,
    },
};

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Look up the hardware mapping for a port.
 * @param[in] port : Port identifier.
 * @return Port configuration, or NULL for an invalid port.
 */
static const rs485_port_config_t *RS485_GetPortConfig(const rs485_port_t port)
{
    if ((uint32_t)port >= (uint32_t)RS485_PORT_COUNT)
    {
        return NULL;
    }

    return &sg_port_config[port];
}

/**
 * @brief Drive the combined DE and active-low RE pins.
 * @param[in] p_config : Valid configuration for the selected port.
 * @param[in] level    : Low for receive mode, high for transmit mode.
 */
static void RS485_WriteDirection(
                             const rs485_port_config_t * const         p_config,
                             const GPIO_PinState                          level
                                                                               )
{
    HAL_GPIO_WritePin(p_config->p_direction_port, p_config->direction_pin,
                      level);
}

/**
 * @brief Initialize the direction GPIOs and select receive mode.
 */
void RS485_Init(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    RS485_USART6_DIR_CLK_ENABLE();
    RS485_LPUART1_DIR_CLK_ENABLE();

    gpio_init.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio_init.Pull  =         GPIO_NOPULL;
    gpio_init.Speed = GPIO_SPEED_FREQ_LOW;

    for (uint32_t index = 0U; index < (uint32_t)RS485_PORT_COUNT; index++)
    {
        const rs485_port_config_t * const p_config = &sg_port_config[index];

        /* Set the output latch low before enabling push-pull mode. */
        RS485_WriteDirection(p_config, GPIO_PIN_RESET);
        gpio_init.Pin = p_config->direction_pin;
        HAL_GPIO_Init(p_config->p_direction_port, &gpio_init);
    }
}

/**
 * @brief Enable the receiver and release the bus.
 */
void RS485_SetReceiveMode(const rs485_port_t port)
{
    const rs485_port_config_t * const p_config = RS485_GetPortConfig(port);

    if (NULL != p_config)
    {
        RS485_WriteDirection(p_config, GPIO_PIN_RESET);
    }
}

/**
 * @brief Disable the receiver and enable the bus driver.
 */
void RS485_SetTransmitMode(const rs485_port_t port)
{
    const rs485_port_config_t * const p_config = RS485_GetPortConfig(port);

    if (NULL != p_config)
    {
        RS485_WriteDirection(p_config, GPIO_PIN_SET);
    }
}

/**
 * @brief Reinitialize the UART at the requested baud rate.
 */
int RS485_SetBaudRate(const rs485_port_t port, const uint32_t baud_rate)
{
    const rs485_port_config_t * const p_config = RS485_GetPortConfig(port);

    if ((NULL == p_config) || (0U == baud_rate) ||
        (!IS_UART_BAUDRATE(baud_rate)))
    {
        return HAL_ERROR;
    }

    if (HAL_OK != HAL_UART_DeInit(p_config->p_uart))
    {
        return HAL_ERROR;
    }

    p_config->p_uart->Init.BaudRate = baud_rate;
    if (HAL_OK != HAL_UART_Init(p_config->p_uart))
    {
        return HAL_ERROR;
    }

    RS485_WriteDirection(p_config, GPIO_PIN_RESET);
    return HAL_OK;
}

/**
 * @brief Transmit a buffer and restore receive mode.
 */
int RS485_Send(
                                    const rs485_port_t                     port,
                                    const uint8_t * const                p_data,
                                    const uint16_t                 length_bytes,
                                    const uint32_t                   timeout_ms
                                                                               )
{
    const rs485_port_config_t * const p_config = RS485_GetPortConfig(port);

    /************ 1. Check the port and buffer ************/
    if ((NULL == p_config) || (NULL == p_data) || (0U == length_bytes))
    {
        return HAL_ERROR;
    }

    /************** 2. Send in transmit mode **************/
    RS485_WriteDirection(p_config, GPIO_PIN_SET);
    /* On success, the blocking HAL call waits for the last bit to leave. */
    const HAL_StatusTypeDef status = HAL_UART_Transmit(p_config->p_uart, p_data,
                                                       length_bytes,
                                                       timeout_ms);

    /************** 3. Return to receive mode *************/
    RS485_WriteDirection(p_config, GPIO_PIN_RESET);
    return status;
}

/**
 * @brief Transmit the characters before the terminating null byte.
 */
int RS485_SendString(const rs485_port_t port, const char * const p_string)
{
    if (NULL == p_string)
    {
        return HAL_ERROR;
    }

    const size_t length_bytes = strlen(p_string);
    if (UINT16_MAX < length_bytes)
    {
        return HAL_ERROR;
    }

    return RS485_Send(port, (const uint8_t *)p_string, (uint16_t)length_bytes,
                      RS485_STRING_TIMEOUT_MS);
}

/**
 * @brief Read one byte with the specified timeout.
 */
int RS485_ReceiveByte(
                                    const rs485_port_t                     port,
                                    uint8_t * const                      p_data,
                                    const uint32_t                   timeout_ms
                                                                               )
{
    const rs485_port_config_t * const p_config = RS485_GetPortConfig(port);

    if ((NULL == p_config) || (NULL == p_data))
    {
        return -1;
    }

    RS485_WriteDirection(p_config, GPIO_PIN_RESET);

    if (HAL_OK ==
        HAL_UART_Receive(p_config->p_uart, p_data, 1U, timeout_ms))
    {
        return 0;
    }

    return -1;
}

/**
 * @brief Drain received bytes until a read times out or fails.
 */
int RS485_Flush(const rs485_port_t port)
{
    uint8_t discarded_byte = 0U;
    int     byte_count     =  0;

    if (NULL == RS485_GetPortConfig(port))
    {
        return -1;
    }

    while (0 == RS485_ReceiveByte(port, &discarded_byte,
                                 RS485_FLUSH_TIMEOUT_MS))
    {
        byte_count++;
    }

    return byte_count;
}

/**************************** Function Definitions ****************************/
