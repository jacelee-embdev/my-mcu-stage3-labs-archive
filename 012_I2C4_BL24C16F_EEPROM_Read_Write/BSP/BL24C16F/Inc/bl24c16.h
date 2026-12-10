/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 *
 * SPDX-License-Identifier: MIT
 *
 * @file bl24c16.h
 *
 * @par dependencies
 * - main.h
 *
 * @author Not specified
 *
 * @brief Declares the BL24C16F I2C EEPROM driver.
 *
 * Processing flow:
 *
 * Initialize the I2C peripheral and bind the caller-owned handle.
 * Use BL24C16F_IsReady to probe the EEPROM.
 * Read and write byte ranges in the 2048-byte address space.
 * Check the returned HAL status before using the result.
 * The eight 256-byte blocks use device addresses 0xA0 to 0xAE.
 *
 * @version Not specified
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __BL24C16_H__
#define __BL24C16_H__

#ifdef __cplusplus
extern "C" {
#endif

/********************************** Includes **********************************/

#include "main.h"               /* Project HAL types                          */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define BL24C16F_TOTAL_SIZE_BYTES       (2048U)   /* Capacity in bytes.       */

#define BL24C16F_PAGE_SIZE_BYTES        (16U)     /* Write page size (bytes). */

#define BL24C16F_BLOCK_SIZE_BYTES       (256U)    /* Block size in bytes.     */

/* Last byte address (0x07FF). */
#define BL24C16F_MAX_ADDR         (BL24C16F_TOTAL_SIZE_BYTES - 1U)

#define BL24C16F_DEV_ADDR_BASE    (0xA0U)         /* Block 0 address (0x50).  */

#define BL24C16F_WRITE_CYCLE_MS   (5U)            /* Typical write cycle, ms. */

#define BL24C16F_DEFAULT_TIMEOUT_MS  (100U)       /* Default timeout in ms.   */

typedef struct
{
  I2C_HandleTypeDef *p_i2c;     /* Bound I2C peripheral handle.               */
  uint32_t timeout_ms;          /* I2C operation timeout in ms.               */
} bl24c16f_handle_t;  /* EEPROM driver handle */

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

/**
 * @brief Bind the EEPROM driver to an initialized I2C peripheral.
 *
 * @param[out] p_device : Non-NULL caller-owned driver handle.
 * @param[in]  p_i2c    : Initialized I2C peripheral handle.
 *
 * @note The driver sets its timeout to BL24C16F_DEFAULT_TIMEOUT_MS.
 */
void BL24C16F_Init(bl24c16f_handle_t *p_device, I2C_HandleTypeDef *p_i2c);

/**
 * @brief Check for an ACK at the first device address (0xA0).
 *
 * @param[in] p_device : Initialized driver handle.
 *
 * @return HAL_StatusTypeDef : HAL probe result or HAL_ERROR for a NULL
 *                             driver or I2C handle.
 */
HAL_StatusTypeDef BL24C16F_IsReady(bl24c16f_handle_t *p_device);

/**
 * @brief Read bytes from consecutive EEPROM addresses.
 *
 * @param[in]  p_device       : Initialized driver handle.
 * @param[in]  memory_address : First EEPROM byte address (0x0000 to 0x07FF).
 * @param[out] p_data         : Destination buffer sized for byte_count bytes.
 * @param[in]  byte_count     : Nonzero number of bytes to read.
 *
 * @return HAL_StatusTypeDef : HAL_OK on success, HAL_ERROR for invalid
 *                             arguments, or the first HAL transfer error.
 *
 * @note An error may leave a partially filled destination buffer.
 */
HAL_StatusTypeDef BL24C16F_Read(
    bl24c16f_handle_t *p_device,
    uint16_t memory_address,
    uint8_t *p_data,
    uint16_t byte_count
);

/**
 * @brief Write bytes in page-sized chunks and poll after each chunk.
 *
 * @param[in] p_device       : Initialized driver handle.
 * @param[in] memory_address : First EEPROM byte address (0x0000 to 0x07FF).
 * @param[in] p_data         : Source buffer of byte_count bytes.
 * @param[in] byte_count     : Nonzero number of bytes to write.
 *
 * @return HAL_StatusTypeDef : HAL_OK on success, HAL_ERROR for invalid
 *                             arguments, the first HAL transfer error, or
 *                             HAL_TIMEOUT from readiness polling.
 *
 * @note An error may leave part of the range written.
 */
HAL_StatusTypeDef BL24C16F_Write(
    bl24c16f_handle_t *p_device,
    uint16_t memory_address,
    const uint8_t *p_data,
    uint16_t byte_count
);

/**
 * @brief Write one byte to EEPROM and wait for readiness.
 *
 * @param[in] p_device       : Initialized driver handle.
 * @param[in] memory_address : EEPROM byte address.
 * @param[in] value          : Byte to write.
 *
 * @return HAL_StatusTypeDef : Result from BL24C16F_Write.
 */
HAL_StatusTypeDef BL24C16F_WriteByte(
    bl24c16f_handle_t *p_device,
    uint16_t memory_address,
    uint8_t value
);

/**
 * @brief Read one byte from EEPROM.
 *
 * @param[in]  p_device       : Initialized driver handle.
 * @param[in]  memory_address : EEPROM byte address.
 * @param[out] p_data         : Destination for the byte.
 *
 * @return HAL_StatusTypeDef : Result from BL24C16F_Read.
 */
HAL_StatusTypeDef BL24C16F_ReadByte(
    bl24c16f_handle_t *p_device,
    uint16_t memory_address,
    uint8_t *p_data
);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif

#endif  /* __BL24C16_H__ */
