/*******************************************************************************
 * @file ram.c
 *
 * @par dependencies
 * - ram.h
 * - string.h
 * - stm32h7xx_hal.h
 * - main.h
 * - usart.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Demonstrates Cortex-M7 function placement in DTCM.
 *
 * The linker assigns .RamFunc a Flash load address and a DTCM execution
 * address. Reset_Handler must copy the section before main() runs. Functions
 * marked with __RAM_FUNC are placed in that section.
 *
 * Run the address report after USART1 is initialized. Call the loop task
 * periodically after GPIO initialization to toggle the LED.
 *
 * @version v1.0 2026-12-12
 *
 * @note Adapted from the teacher's RAM execution example.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "ram.h"                   /* Module header                           */

#include <string.h>                /* C standard library                      */

#include "stm32h7xx_hal.h"         /* MCU SDK / HAL                           */

#include "main.h"                  /* Project headers                         */
#include "usart.h"

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define RAM_DTCM_BASE_ADDR  (0x20000000U) /* Cortex-M7 DTCM base address.     */
#define RAM_DTCM_SIZE_BYTES (0x00020000U) /* Cortex-M7 DTCM size in bytes.    */

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Send a null-terminated string through USART1.
 * @param[in] p_string : Text to send.
 */
static void RAM_SendString(const char * const p_string)
{
    HAL_UART_Transmit(&huart1,
                      (const uint8_t *)p_string,
                      (uint16_t)strlen(p_string),
                      HAL_MAX_DELAY);
}

/**
 * @brief Send a 32-bit value as eight uppercase hexadecimal digits.
 * @param[in] value : Value to send after the 0x prefix.
 */
static void RAM_SendHex32(const uint32_t value)
{
    static const char s_hex_digits[] = "0123456789ABCDEF";
    char hex_buffer[11];

    hex_buffer[0] = '0';
    hex_buffer[1] = 'x';
    for (uint32_t digit_index = 0U; digit_index < 8U; digit_index++)
    {
        hex_buffer[2U + digit_index] =
            s_hex_digits[(value >> (28U - (digit_index * 4U))) & 0xFU];
    }

    hex_buffer[10] = '\0';
    RAM_SendString(hex_buffer);
}

/**
 * @brief Provide a function in the default Flash text section.
 * @return This function's entry address.
 */
static uint32_t RAM_GetFlashSelfAddress(void)
{
    return (uint32_t)(void *)RAM_GetFlashSelfAddress;
}

/**
 * @brief Provide a function in the .RamFunc section.
 * @return This function's linked entry address.
 */
__RAM_FUNC static uint32_t RAM_GetDtcmSelfAddress(void)
{
    return (uint32_t)(void *)RAM_GetDtcmSelfAddress;
}

/**
 * @brief Toggle the board LED from a function placed in .RamFunc.
 * @note HAL_GPIO_TogglePin executes from the default Flash text section.
 */
__RAM_FUNC static void RAM_ToggleLed(void)
{
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
}

/**
 * @brief Check whether an address lies within Cortex-M7 DTCM.
 * @param[in] address : Address to check.
 * @retval 1 The address is within DTCM.
 * @retval 0 The address is outside DTCM.
 */
static uint8_t RAM_IsAddressInDtcm(const uint32_t address)
{
    return (address >= RAM_DTCM_BASE_ADDR) &&
           (address < (RAM_DTCM_BASE_ADDR + RAM_DTCM_SIZE_BYTES));
}

/**
 * @brief Report the sample function addresses through USART1.
 * @note An address check verifies linker placement.
 */
void RAM_RunDemo(void)
{
    const uint32_t flash_address  = (uint32_t)(void *)RAM_GetFlashSelfAddress;
    const uint32_t dtcm_address   =  (uint32_t)(void *)RAM_GetDtcmSelfAddress;
    const uint32_t toggle_address =           (uint32_t)(void *)RAM_ToggleLed;

    /************ 1. Report function addresses ************/
    RAM_SendString("\r\n===== RAM Execute Demo =====\r\n");

    RAM_SendString("Flash function addr : ");
    RAM_SendHex32(flash_address);
    RAM_SendString(RAM_IsAddressInDtcm(flash_address)
                       ? " [RAM]\r\n" : " [Flash]\r\n");

    RAM_SendString("RAM function addr   : ");
    RAM_SendHex32(dtcm_address);
    RAM_SendString(RAM_IsAddressInDtcm(dtcm_address)
                       ? " [RAM]\r\n" : " [Flash]\r\n");

    RAM_SendString("RAM_ToggleLed addr  : ");
    RAM_SendHex32(toggle_address);
    RAM_SendString(RAM_IsAddressInDtcm(toggle_address)
                       ? " [RAM]\r\n" : " [Flash]\r\n");

    /*************** 2. Check DTCM placement **************/
    if (!RAM_IsAddressInDtcm(dtcm_address) ||
        !RAM_IsAddressInDtcm(toggle_address))
    {
        RAM_SendString("ERROR: .RamFunc not in RAM, check linker/startup.\r\n");
        return;
    }

    RAM_SendString("Calling RAM_ToggleLed() from RAM ... OK\r\n");
    RAM_SendString("PB1 LED toggles every 500 ms via RAM function.\r\n");
}

/**
 * @brief Call the RAM function to toggle the board LED once.
 */
void RAM_RunLoopTask(void)
{
    RAM_ToggleLed();
}

/**************************** Function Definitions ****************************/
