/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file norflash.h
 *
 * @par dependencies
 * - main.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Provides QSPI NOR flash identification, read, write, and erase.
 *
 * Processing flow:
 *
 * Initialize QUADSPI with MX_QUADSPI_Init(), then call
 * norflash_init() before accessing the external flash.
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#ifndef __BSP_NORFLASH_H
#define __BSP_NORFLASH_H

/****************************** Includes ******************************/
#include "main.h"
/****************************** Includes ******************************/

/****************************** Defines ******************************/
/* Manufacturer and device identifiers returned by 0x90. */
#define W25Q80    0xEF13U
#define W25Q16    0xEF14U
#define W25Q32    0xEF15U
#define W25Q64    0xEF16U
#define W25Q128   0xEF17U
#define W25Q256   0xEF18U
#define GD25Q256  0xC818U
#define BY25Q64   0x6816U
#define BY25Q128  0x6817U
#define BY25Q256  0x6818U
#define NM25Q64   0x5216U
#define NM25Q128  0x5217U

/* Flash geometry in bytes. */
#define NORFLASH_SECTOR_SIZE   4096U
#define NORFLASH_PAGE_SIZE     256U
#define NORFLASH_SIZE_W25Q256  (32U * 1024U * 1024U)

extern uint16_t g_norflash_type;

/* SPI NOR command opcodes. */
#define FLASH_WRITE_ENABLE            0x06U
#define FLASH_WRITE_DISABLE           0x04U
#define FLASH_READ_STATUS_REG1        0x05U
#define FLASH_READ_STATUS_REG2        0x35U
#define FLASH_READ_STATUS_REG3        0x15U
#define FLASH_WRITE_STATUS_REG1       0x01U
#define FLASH_WRITE_STATUS_REG2       0x31U
#define FLASH_WRITE_STATUS_REG3       0x11U
#define FLASH_FAST_READ_QUAD          0xEBU
#define FLASH_PAGE_PROGRAM_QUAD       0x32U
#define FLASH_SECTOR_ERASE            0x20U
#define FLASH_CHIP_ERASE              0xC7U
#define FLASH_MANUFACTURER_DEVICE_ID  0x90U
#define FLASH_JEDEC_DEVICE_ID         0x9FU
#define FLASH_ENABLE_4_BYTE_ADDRESS   0xB7U
/****************************** Defines ******************************/

/************************ Function Declarations ************************/

/**
 * @brief Identifies the flash and configures its access mode.
 *
 * Reads both identification values, enables quad I/O, and selects four-byte
 * addressing for supported 256 Mbit devices.
 *
 * @return uint8_t Initialization result.
 * @retval 0 Initialization succeeded.
 * @retval 1 Identification or mode configuration failed.
 */
uint8_t norflash_init(void);

/**
 * @brief Reads the three-byte JEDEC identification.
 *
 * @return uint32_t Manufacturer, memory type, and capacity ID bytes.
 */
uint32_t norflash_read_jedec_id(void);

/**
 * @brief Reads the two-byte manufacturer and device ID.
 *
 * @return uint16_t Manufacturer byte followed by the device byte.
 */
uint16_t norflash_read_id(void);

/**
 * @brief Sets the flash Quad Enable bit if needed.
 */
void norflash_enable_quad_mode(void);

/**
 * @brief Clears the flash Quad Enable bit if needed.
 */
void norflash_disable_quad_mode(void);

/**
 * @brief Sets the flash write-enable latch.
 */
void norflash_write_enable(void);

/**
 * @brief Clears the flash write-enable latch.
 */
void norflash_write_disable(void);

/**
 * @brief Reads a flash status register.
 *
 * @param[in] register_number Status register number (1, 2, or 3).
 * @return uint8_t Byte read from the selected status register.
 */
uint8_t norflash_read_status_register(uint8_t register_number);

/**
 * @brief Writes a flash status register.
 *
 * @param[in] register_number Status register number (1, 2, or 3).
 * @param[in] register_value Byte to write to the status register.
 */
void norflash_write_status_register(uint8_t register_number,
                                    uint8_t register_value);

/**
 * @brief Erases the entire flash and waits for completion.
 */
void norflash_erase_chip(void);

/**
 * @brief Erases a single flash sector.
 *
 * @param[in] sector_index Zero-based sector index, not a byte address.
 */
void norflash_erase_sector(uint32_t sector_index);

/**
 * @brief Reads bytes from the flash using a quad data phase.
 *
 * @param[out] p_buffer Destination buffer for the received data.
 * @param[in] address Starting byte address in the external flash.
 * @param[in] data_length Number of bytes to transfer.
 */
void norflash_read(uint8_t *p_buffer, uint32_t address, uint32_t data_length);

/**
 * @brief Programs pre-erased bytes across pages.
 *
 * The target bytes must be erased before this call.
 *
 * @param[in] p_buffer Source buffer containing the data to write.
 * @param[in] address Starting byte address in the external flash.
 * @param[in] data_length Number of bytes to transfer.
 */
void norflash_write_without_erase(uint8_t *p_buffer,
                                  uint32_t address,
                                  uint32_t data_length);

/**
 * @brief Writes bytes and erases sectors as required.
 *
 * Reads each affected sector and checks the target bytes. When an erase is
 * needed, merges the new data and rewrites the sector.
 *
 * @param[in] p_buffer Source buffer containing the data to write.
 * @param[in] address Starting byte address in the external flash.
 * @param[in] data_length Number of bytes to transfer.
 */
void norflash_write(uint8_t *p_buffer, uint32_t address, uint32_t data_length);

/************************ Function Declarations ************************/

#endif /* End of __BSP_NORFLASH_H */
