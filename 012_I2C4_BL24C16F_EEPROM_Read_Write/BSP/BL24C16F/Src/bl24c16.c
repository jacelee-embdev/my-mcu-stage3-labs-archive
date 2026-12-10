/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 *
 * SPDX-License-Identifier: MIT
 *
 * @file bl24c16.c
 *
 * @par dependencies
 * - bl24c16.h
 *
 * @author Not specified
 *
 * @brief Implements BL24C16F I2C EEPROM access.
 *
 * Processing flow:
 *
 * Encode A10 through A8 in the HAL device address.
 * Pass A7 through A0 as the EEPROM word address.
 * Read up to each 256-byte block boundary before switching addresses.
 * Write up to each 16-byte page boundary and poll for an ACK.
 * For 0x0156, use device address 0xA2 and word address 0x56.
 * For 0x0234, use device address 0xA4 and word address 0x34.
 *
 * @version Not specified
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "bl24c16.h"           /* Module header                              */

/********************************** Includes **********************************/

/***************************** Private Functions ******************************/

/**
 * @brief Encode A10 through A8 in the HAL I2C device address.
 *
 * @param[in] memory_address : EEPROM byte address from 0x0000 to 0x07FF.
 *
 * @return uint16_t : Write-form address from 0xA0 to 0xAE, with bit 0 clear.
 */
static uint16_t BL24C16F_GetDeviceAddress(uint16_t memory_address)
{
  return (uint16_t)(BL24C16F_DEV_ADDR_BASE |
                    (((memory_address >> 8U) & 0x07U) << 1U));
}

/**
 * @brief Poll the written block until the EEPROM acknowledges.
 *
 * @param[in] p_device       : Driver handle with an initialized I2C peripheral.
 * @param[in] memory_address : EEPROM address in the block just written.
 *
 * @return HAL_StatusTypeDef : Polling result.
 * @retval HAL_OK      The device acknowledged.
 * @retval HAL_TIMEOUT The elapsed time exceeded the configured timeout.
 */
static HAL_StatusTypeDef BL24C16F_WaitForWriteCycle(
    bl24c16f_handle_t *p_device,
    uint16_t memory_address
)
{
  uint32_t start_tick_ms = HAL_GetTick();
  uint16_t device_address = BL24C16F_GetDeviceAddress(memory_address);

  while (HAL_I2C_IsDeviceReady(p_device->p_i2c,
                              device_address, 1U, 1U) != HAL_OK)
  {
    if ((HAL_GetTick() - start_tick_ms) > p_device->timeout_ms)
    {
      return HAL_TIMEOUT;
    }
  }

  return HAL_OK;
}

/**
 * @brief Check that a nonempty transfer fits in EEPROM.
 *
 * @param[in] memory_address : First EEPROM byte address.
 * @param[in] byte_count     : Transfer length in bytes.
 *
 * @return HAL_StatusTypeDef : Range check result.
 * @retval HAL_OK    The range fits in EEPROM.
 * @retval HAL_ERROR The length is zero or the range exceeds capacity.
 */
static HAL_StatusTypeDef BL24C16F_CheckTransferRange(
    uint16_t memory_address,
    uint16_t byte_count
)
{
  if ((byte_count == 0U) ||
      ((uint32_t)memory_address + byte_count > BL24C16F_TOTAL_SIZE_BYTES))
  {
    return HAL_ERROR;
  }

  return HAL_OK;
}

/***************************** Private Functions ******************************/

/****************************** Public Functions ******************************/

/**
 * @brief Bind the I2C peripheral and set the default timeout.
 *
 * @param[out] p_device : Non-NULL driver handle to initialize.
 * @param[in]  p_i2c    : Initialized I2C peripheral handle.
 */
void BL24C16F_Init(bl24c16f_handle_t *p_device, I2C_HandleTypeDef *p_i2c)
{
  p_device->p_i2c = p_i2c;
  p_device->timeout_ms = BL24C16F_DEFAULT_TIMEOUT_MS;
}

/**
 * @brief Probe the EEPROM using its first 256-byte block address.
 *
 * @param[in] p_device : Initialized driver handle.
 *
 * @return HAL_StatusTypeDef : HAL probe result or HAL_ERROR for a NULL
 *                             driver or I2C handle.
 */
HAL_StatusTypeDef BL24C16F_IsReady(bl24c16f_handle_t *p_device)
{
  if ((p_device == NULL) || (p_device->p_i2c == NULL))
  {
    return HAL_ERROR;
  }

  return HAL_I2C_IsDeviceReady(p_device->p_i2c, BL24C16F_DEV_ADDR_BASE,
                               3U, p_device->timeout_ms);
}

/**
 * @brief Read one EEPROM byte through BL24C16F_Read.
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
)
{
  return BL24C16F_Read(p_device, memory_address, p_data, 1U);
}

/**
 * @brief Write one EEPROM byte through BL24C16F_Write.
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
)
{
  return BL24C16F_Write(p_device, memory_address, &value, 1U);
}

/**
 * @brief Read a contiguous range of EEPROM bytes.
 *
 * @param[in]  p_device       : Initialized driver handle.
 * @param[in]  memory_address : First EEPROM byte address.
 * @param[out] p_data         : Destination buffer sized for byte_count bytes.
 * @param[in]  byte_count     : Nonzero number of bytes to read.
 *
 * @return HAL_StatusTypeDef : HAL_OK on success, HAL_ERROR for invalid
 *                             arguments, or the first HAL transfer error.
 *
 * @note Each transfer stays within one 256-byte block. The next block
 *       uses the next device address. An error may leave a partial read.
 */
HAL_StatusTypeDef BL24C16F_Read(
    bl24c16f_handle_t *p_device,
    uint16_t memory_address,
    uint8_t *p_data,
    uint16_t byte_count
)
{
  HAL_StatusTypeDef status;

  if ((p_device == NULL) || (p_device->p_i2c == NULL) || (p_data == NULL))
  {
    return HAL_ERROR;
  }

  status = BL24C16F_CheckTransferRange(memory_address, byte_count);
  if (status != HAL_OK)
  {
    return status;
  }

  while (byte_count > 0U)
  {
    /* Keep this read within the current 256-byte block. */
    uint16_t block_bytes_remaining = BL24C16F_BLOCK_SIZE_BYTES -
        (memory_address & (BL24C16F_BLOCK_SIZE_BYTES - 1U));
    uint16_t chunk_size_bytes =
        (byte_count < block_bytes_remaining) ? byte_count
                                        : block_bytes_remaining;
    uint16_t device_address = BL24C16F_GetDeviceAddress(memory_address);

    status = HAL_I2C_Mem_Read(p_device->p_i2c,
                              device_address,               /* HAL address. */
                              (uint16_t)(memory_address & 0xFFU), /* A7:A0 */
                              I2C_MEMADD_SIZE_8BIT,
                              p_data,
                              chunk_size_bytes,
                              p_device->timeout_ms);
    if (status != HAL_OK)
    {
      return status;
    }

    memory_address += chunk_size_bytes;
    p_data += chunk_size_bytes;
    byte_count -= chunk_size_bytes;
  }

  return HAL_OK;
}

/**
 * @brief Write a contiguous range of EEPROM bytes.
 *
 * @param[in] p_device       : Initialized driver handle.
 * @param[in] memory_address : First EEPROM byte address.
 * @param[in] p_data         : Source buffer of byte_count bytes.
 * @param[in] byte_count     : Nonzero number of bytes to write.
 *
 * @return HAL_StatusTypeDef : HAL_OK on success, HAL_ERROR for invalid
 *                             arguments, the first HAL transfer error, or
 *                             HAL_TIMEOUT from readiness polling.
 *
 * @note Each transfer stays within one 16-byte page. Poll for an ACK
 *       before writing the next chunk. An error may leave a partial write.
 */
HAL_StatusTypeDef BL24C16F_Write(
    bl24c16f_handle_t *p_device,
    uint16_t memory_address,
    const uint8_t *p_data,
    uint16_t byte_count
)
{
  HAL_StatusTypeDef status;

  if ((p_device == NULL) || (p_device->p_i2c == NULL) || (p_data == NULL))
  {
    return HAL_ERROR;
  }

  status = BL24C16F_CheckTransferRange(memory_address, byte_count);
  if (status != HAL_OK)
  {
    return status;
  }

  while (byte_count > 0U)
  {
    /* Keep this write within the current 16-byte page. */
    uint16_t page_offset = memory_address & (BL24C16F_PAGE_SIZE_BYTES - 1U);
    uint16_t page_bytes_remaining = BL24C16F_PAGE_SIZE_BYTES - page_offset;
    uint16_t chunk_size_bytes =
        (byte_count < page_bytes_remaining) ? byte_count
                                        : page_bytes_remaining;
    uint16_t device_address = BL24C16F_GetDeviceAddress(memory_address);

    status = HAL_I2C_Mem_Write(p_device->p_i2c,
                               device_address,              /* HAL address. */
                               (uint16_t)(memory_address & 0xFFU), /* A7:A0 */
                               I2C_MEMADD_SIZE_8BIT,
                               (uint8_t *)p_data,
                               chunk_size_bytes,
                               p_device->timeout_ms);
    if (status != HAL_OK)
    {
      return status;
    }

    /* Wait for the page write to commit before moving on. */
    status = BL24C16F_WaitForWriteCycle(p_device, memory_address);
    if (status != HAL_OK)
    {
      return status;
    }

    memory_address += chunk_size_bytes;
    p_data += chunk_size_bytes;
    byte_count -= chunk_size_bytes;
  }

  return HAL_OK;
}

/****************************** Public Functions ******************************/
