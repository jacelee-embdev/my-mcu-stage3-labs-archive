/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file ctiic.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declares the software I2C interface for touch controllers.
 *
 * Processing flow:
 *
 * Initialize the two GPIO lines before issuing bus transactions.
 * Use the start, stop, byte transfer, and acknowledge operations.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __CTIIC_H__
#define __CTIIC_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

/********************************** Includes **********************************/

/********************************** Declaring *********************************/

/** @brief Configure the touch I2C GPIO lines and leave the bus idle. */
void CTIIC_Init(void);

/** @brief Generate an I2C start or repeated-start condition. */
void CTIIC_Start(void);

/** @brief Generate an I2C stop condition. */
void CTIIC_Stop(void);

/**
 * @brief Wait for the controller to acknowledge a transmitted byte.
 * @retval 0 The controller acknowledged.
 * @retval 1 The wait timed out and a stop condition was issued.
 */
uint8_t CTIIC_WaitAck(void);

/** @brief Acknowledge a received byte to request more data. */
void CTIIC_Ack(void);

/** @brief End byte reception with a negative acknowledgement. */
void CTIIC_Nack(void);

/**
 * @brief Transmit a byte, most significant bit first.
 * @param[in] data : Byte to transmit.
 */
void CTIIC_SendByte(uint8_t data);

/**
 * @brief Receive a byte and signal whether another byte is expected.
 * @param[in] ack : Nonzero to acknowledge or zero to end reception.
 * @return Byte sampled from the bus.
 */
uint8_t CTIIC_ReadByte(uint8_t ack);

/********************************** Declaring *********************************/

#endif  /* __CTIIC_H__ */
