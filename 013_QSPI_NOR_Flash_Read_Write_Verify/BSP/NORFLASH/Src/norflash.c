/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file norflash.c
 *
 * @par dependencies
 * - norflash.h
 * - qspi.h
 * - stdio.h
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

#include "norflash.h"
#include "qspi.h"
#include <stdio.h>

/****************************** Defines ******************************/
#define GD25Q256E_JEDEC_ID          0xC84019U
#define GD25Q256E_SR2_ADS           0x01U
#define GD25Q256E_SR2_QE            0x02U
#define GD25Q256E_QUAD_OUTPUT_READ  0x6BU

/********************** File Scope Variables **********************/
uint16_t g_norflash_type;  /* Identified flash type. */

/* QSPI address-size encoding: 2 for 24 bits, 3 for 32 bits. */
static volatile uint8_t g_norflash_address_mode = 2U;

/* Sector scratch buffer used for read-modify-write operations. */
static uint8_t g_norflash_sector_buffer[NORFLASH_SECTOR_SIZE];

/****************** Private Function Declarations ******************/
static void norflash_wait_busy(void);
static void norflash_write_page(uint8_t *p_buffer, uint32_t address,
                                uint16_t data_length);

/**
 * @brief Maps a JEDEC ID to a supported flash type.
 *
 * @param[in] jedec_id Three-byte JEDEC identification value.
 * @return uint16_t Flash type, or zero for an unsupported device.
 */
static uint16_t norflash_type_from_jedec(uint32_t jedec_id)
{
    if (GD25Q256E_JEDEC_ID == jedec_id)
    {
        return GD25Q256;
    }

    if (0xEFU != ((jedec_id >> 16) & 0xFFU))
    {
        return 0;
    }

    switch (jedec_id & 0xFFU)
    {
        case 0x19U:
            return W25Q256;
        case 0x18U:
            return W25Q256;
        case 0x17U:
            return W25Q128;
        case 0x16U:
            return W25Q64;
        default:
            return 0;
    }
}

/**
 * @brief Resolves the flash type using both device IDs.
 *
 * Prefers a supported 0x90 ID and uses the JEDEC ID as a fallback.
 *
 * @param[in] jedec_id Three-byte identification returned by opcode 0x9F.
 * @param[in] manufacturer_device_id Two-byte ID returned by opcode 0x90.
 * @return uint16_t Flash type, or zero for an unsupported device.
 */
static uint16_t norflash_resolve_chip_id(uint32_t jedec_id,
                                         uint16_t manufacturer_device_id)
{
    if (GD25Q256 == manufacturer_device_id ||
        W25Q128 == manufacturer_device_id ||
        W25Q256 == manufacturer_device_id ||
        BY25Q128 == manufacturer_device_id ||
        BY25Q256 == manufacturer_device_id)
    {
        return manufacturer_device_id;
    }

    return norflash_type_from_jedec(jedec_id);
}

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
uint8_t norflash_init(void)
{
    uint8_t status_register = 0U;
    uint32_t jedec_id = 0U;
    uint16_t manufacturer_device_id = 0U;
    uint8_t status = 0U;

    g_norflash_address_mode = 2U;

    // 1. Read the JEDEC ID in single-line mode.
    jedec_id = norflash_read_jedec_id();

    // 2. Enable quad I/O and read the manufacturer/device ID.
    norflash_enable_quad_mode();
    manufacturer_device_id = norflash_read_id();

    g_norflash_type = norflash_resolve_chip_id(jedec_id,
                                              manufacturer_device_id);

    // 3. Configure four-byte addressing for supported 256 Mbit chips.
    if (GD25Q256 == g_norflash_type)
    {
        // On this part, ADS and QE are both in status register 2.
        norflash_wait_busy();
        qspi_send_command(FLASH_ENABLE_4_BYTE_ADDRESS, 0,
                          QSPI_MAKE_MODE(1, 0, 0, 0), 0);
        status_register = norflash_read_status_register(2);
        if ((GD25Q256E_SR2_ADS | GD25Q256E_SR2_QE) ==
            (status_register & (GD25Q256E_SR2_ADS | GD25Q256E_SR2_QE)))
        {
            g_norflash_address_mode = 3U;
        }
        else
        {
            status = 1U;
        }
    }
    else if (W25Q256 == g_norflash_type || BY25Q256 == g_norflash_type)
    {
        g_norflash_address_mode = 3U;
        status_register = norflash_read_status_register(3);

        if (0U == (status_register & 0x01U))
        {
            norflash_write_enable();
            status_register |= (uint8_t)(1U << 1);
            norflash_write_status_register(3, status_register);
            HAL_Delay(20);
        }

        norflash_write_enable();
        qspi_send_command(FLASH_ENABLE_4_BYTE_ADDRESS, 0,
                          QSPI_MAKE_MODE(1, 0, 0, 0), 0);
    }
    else if (0U == g_norflash_type)
    {
        status = 1U;
    }

    printf("NOR Flash JEDEC: 0x%06lX, ID(0x90): 0x%04X, "
           "type: 0x%04X, addr: %u-bit\r\n",
           (unsigned long)jedec_id, manufacturer_device_id, g_norflash_type,
           (unsigned int)(g_norflash_address_mode * 8U + 8U));

    return status;
}

/**
 * @brief Waits for the flash write-in-progress bit to clear.
 */
static void norflash_wait_busy(void)
{
    while (0U != (norflash_read_status_register(1) & 0x01U))
    {
    }
}

/**
 * @brief Sets the flash Quad Enable bit if needed.
 */
void norflash_enable_quad_mode(void)
{
    uint8_t status_register_2 = norflash_read_status_register(2);

    if (0U == (status_register_2 & 0x02U))
    {
        norflash_write_enable();
        status_register_2 |= (uint8_t)(1U << 1);
        norflash_write_status_register(2, status_register_2);
    }
}

/**
 * @brief Clears the flash Quad Enable bit if needed.
 */
void norflash_disable_quad_mode(void)
{
    uint8_t status_register_2 = norflash_read_status_register(2);

    if (0U != (status_register_2 & 0x02U))
    {
        norflash_write_enable();
        status_register_2 &= (uint8_t)~(1U << 1);
        norflash_write_status_register(2, status_register_2);
    }
}

/**
 * @brief Sets the flash write-enable latch.
 */
void norflash_write_enable(void)
{
    qspi_send_command(FLASH_WRITE_ENABLE, 0, QSPI_MAKE_MODE(1, 0, 0, 0), 0);
}

/**
 * @brief Clears the flash write-enable latch.
 */
void norflash_write_disable(void)
{
    qspi_send_command(FLASH_WRITE_DISABLE, 0, QSPI_MAKE_MODE(1, 0, 0, 0), 0);
}

/**
 * @brief Reads a flash status register.
 *
 * @param[in] register_number Status register number (1, 2, or 3).
 * @return uint8_t Byte read from the selected status register.
 */
uint8_t norflash_read_status_register(uint8_t register_number)
{
    uint8_t command = 0U;
    uint8_t byte = 0;

    switch (register_number)
    {
        case 2:
            command = FLASH_READ_STATUS_REG2;
            break;
        case 3:
            command = FLASH_READ_STATUS_REG3;
            break;
        default:
            command = FLASH_READ_STATUS_REG1;
            break;
    }

    qspi_send_command(command, 0, QSPI_MAKE_MODE(1, 0, 0, 1), 0);
    qspi_receive(&byte, 1);
    return byte;
}

/**
 * @brief Writes a flash status register.
 *
 * @param[in] register_number Status register number (1, 2, or 3).
 * @param[in] register_value Byte to write to the status register.
 */
void norflash_write_status_register(uint8_t register_number,
                                    uint8_t register_value)
{
    uint8_t command = 0U;

    switch (register_number)
    {
        case 2:
            command = FLASH_WRITE_STATUS_REG2;
            break;
        case 3:
            command = FLASH_WRITE_STATUS_REG3;
            break;
        default:
            command = FLASH_WRITE_STATUS_REG1;
            break;
    }

    qspi_send_command(command, 0, QSPI_MAKE_MODE(1, 0, 0, 1), 0);
    qspi_transmit(&register_value, 1);
}

/**
 * @brief Reads the three-byte JEDEC identification.
 *
 * @return uint32_t Manufacturer, memory type, and capacity ID bytes.
 */
uint32_t norflash_read_jedec_id(void)
{
    uint8_t id_bytes[3] = {0};

    qspi_send_command(FLASH_JEDEC_DEVICE_ID, 0, QSPI_MAKE_MODE(1, 0, 0, 1), 0);
    (void)qspi_receive(id_bytes, 3);

    return ((uint32_t)id_bytes[0] << 16) | ((uint32_t)id_bytes[1] << 8) |
           id_bytes[2];
}

/**
 * @brief Reads the two-byte manufacturer and device ID.
 *
 * @return uint16_t Manufacturer byte followed by the device byte.
 */
uint16_t norflash_read_id(void)
{
    uint8_t id_bytes[2] = {0};
    uint16_t device_id = 0U;

    qspi_send_command(FLASH_MANUFACTURER_DEVICE_ID, 0,
                      (uint8_t)((1U << 6) | (2U << 4) |
                            (1U << 2) | (1U << 0)), 0);
    (void)qspi_receive(id_bytes, 2);
    device_id = (uint16_t)(((uint16_t)id_bytes[0] << 8) | id_bytes[1]);

    if (W25Q256 == device_id || BY25Q256 == device_id)
    {
        g_norflash_address_mode = 3U;
    }

    return device_id;
}

/**
 * @brief Reads bytes from the flash using a quad data phase.
 *
 * @param[out] p_buffer Destination buffer for the received data.
 * @param[in] address Starting byte address in the external flash.
 * @param[in] data_length Number of bytes to transfer.
 */
void norflash_read(uint8_t *p_buffer, uint32_t address, uint32_t data_length)
{
    if (GD25Q256 == g_norflash_type)
    {
        // 0x6B uses one address line and eight dummy cycles.
        qspi_send_command(GD25Q256E_QUAD_OUTPUT_READ, address,
                          QSPI_MAKE_MODE(1, 1, g_norflash_address_mode, 3), 8);
    }
    else
    {
        qspi_send_command(FLASH_FAST_READ_QUAD, address,
                          QSPI_MAKE_MODE(1, 3, g_norflash_address_mode, 3), 6);
    }
    qspi_receive(p_buffer, data_length);
}

/**
 * @brief Programs data within a single flash page.
 *
 * The write must fit in one page and must not cross a page boundary.
 *
 * @param[in] p_buffer Source buffer containing the data to write.
 * @param[in] address Starting byte address in the external flash.
 * @param[in] data_length Number of bytes to transfer.
 */
static void norflash_write_page(uint8_t *p_buffer,
                                uint32_t address,
                                uint16_t data_length)
{
    norflash_write_enable();
    qspi_send_command(FLASH_PAGE_PROGRAM_QUAD, address,
                      QSPI_MAKE_MODE(1, 1, g_norflash_address_mode, 3), 0);
    qspi_transmit(p_buffer, data_length);
    norflash_wait_busy();
}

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
                                  uint32_t data_length)
{
    uint16_t page_remaining = (uint16_t)(NORFLASH_PAGE_SIZE -
                                         (address % NORFLASH_PAGE_SIZE));

    if (data_length <= page_remaining)
    {
        page_remaining = (uint16_t)data_length;
    }

    while (1)
    {
        norflash_write_page(p_buffer, address, page_remaining);

        if (data_length == page_remaining)
        {
            break;
        }

        p_buffer += page_remaining;
        address += page_remaining;
        data_length -= page_remaining;

        page_remaining = (data_length > NORFLASH_PAGE_SIZE) ?
                           NORFLASH_PAGE_SIZE : (uint16_t)data_length;
    }
}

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
void norflash_write(uint8_t *p_buffer, uint32_t address, uint32_t data_length)
{
    uint32_t sector_index = 0U;
    uint16_t sector_offset = 0U;
    uint16_t sector_remaining = 0U;
    uint16_t byte_index = 0U;

    sector_index = address / NORFLASH_SECTOR_SIZE;
    sector_offset = (uint16_t)(address % NORFLASH_SECTOR_SIZE);
    sector_remaining = (uint16_t)(NORFLASH_SECTOR_SIZE - sector_offset);

    if (data_length <= sector_remaining)
    {
        sector_remaining = (uint16_t)data_length;
    }

    while (1)
    {
        // Read the sector before deciding whether it needs to be erased.
        norflash_read(g_norflash_sector_buffer,
                      sector_index * NORFLASH_SECTOR_SIZE,
                      NORFLASH_SECTOR_SIZE);

        for (byte_index = 0; byte_index < sector_remaining; byte_index++)
        {
            if (0xFFU != g_norflash_sector_buffer[sector_offset + byte_index])
            {
                break;
            }
        }

        if (byte_index < sector_remaining)
        {
            norflash_erase_sector(sector_index);

            for (byte_index = 0; byte_index < sector_remaining; byte_index++)
            {
                g_norflash_sector_buffer[sector_offset + byte_index] =
                    p_buffer[byte_index];
            }

            norflash_write_without_erase(g_norflash_sector_buffer,
                                         sector_index * NORFLASH_SECTOR_SIZE,
                                         NORFLASH_SECTOR_SIZE);
        }
        else
        {
            norflash_write_without_erase(p_buffer, address, sector_remaining);
        }

        if (data_length == sector_remaining)
        {
            break;
        }

        sector_index++;
        sector_offset = 0;
        p_buffer += sector_remaining;
        address += sector_remaining;
        data_length -= sector_remaining;
        sector_remaining = (data_length > NORFLASH_SECTOR_SIZE) ?
                           NORFLASH_SECTOR_SIZE : (uint16_t)data_length;
    }
}

/**
 * @brief Erases the entire flash and waits for completion.
 */
void norflash_erase_chip(void)
{
    norflash_write_enable();
    norflash_wait_busy();
    qspi_send_command(FLASH_CHIP_ERASE, 0, QSPI_MAKE_MODE(1, 0, 0, 0), 0);
    norflash_wait_busy();
}

/**
 * @brief Erases a single flash sector.
 *
 * @param[in] sector_index Zero-based sector index, not a byte address.
 */
void norflash_erase_sector(uint32_t sector_index)
{
    uint32_t address = sector_index * NORFLASH_SECTOR_SIZE;

    norflash_write_enable();
    norflash_wait_busy();
    qspi_send_command(FLASH_SECTOR_ERASE, address,
                      QSPI_MAKE_MODE(1, 1, g_norflash_address_mode, 0), 0);
    norflash_wait_busy();
}
