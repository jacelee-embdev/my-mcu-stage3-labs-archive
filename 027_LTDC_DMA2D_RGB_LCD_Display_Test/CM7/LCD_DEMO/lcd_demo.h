/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file lcd_demo.h
 *
 * @par dependencies
 * - None
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the RGB LCD display test sequence.
 *
 * Processing flow:
 *
 * Initialize the LCD and its frame buffer before starting the sequence.
 * Poll the sequence from the application loop.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __LCD_DEMO_H__
#define __LCD_DEMO_H__

/********************************* Declaring **********************************/

/**
 * @brief Draw the first test frame when the LCD is ready.
 */
void LCDDemo_Init(void);

/**
 * @brief Advance to the next frame when the current display time expires.
 */
void LCDDemo_Run(void);

/********************************* Declaring **********************************/

#endif  /* __LCD_DEMO_H__ */
