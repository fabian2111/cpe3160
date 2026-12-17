/*
 * lcd_i2c.c
 *
 *  Created on: Dec 16, 2026
 *      Author: miguel
 */


#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>

#define LCD_ADDR 0x27   /* 7-bit address. Try 0x3F if 0x27 doesn't respond */

int  LCD_Init(void);                       /* 0 = OK, -1 = I2C failure */
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *s);

#endif
