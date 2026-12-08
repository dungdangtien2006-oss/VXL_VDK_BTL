#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "main.h"
#include <stdint.h>

#define LCD_DEFAULT_ADDR_7BIT  0x21U
#define LCD_DEFAULT_ADDR_8BIT  (LCD_DEFAULT_ADDR_7BIT << 1)

void lcd_driver_init(I2C_HandleTypeDef *bus);
void lcd_clear_screen(void);
void lcd_goto(uint8_t row, uint8_t col);
void lcd_puts(const char *text);
void lcd_put_int(int value);

#endif /* INC_LCD_H_ */
