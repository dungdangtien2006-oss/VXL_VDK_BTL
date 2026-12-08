#include "lcd.h"
#include <stdio.h>

#define LCD_BIT_RS_DATA      0x01U
#define LCD_BIT_EN           0x04U
#define LCD_BIT_BACKLIGHT    0x08U

#define LCD_CMD_CLEAR        0x01U
#define LCD_CMD_ENTRY_INC    0x06U
#define LCD_CMD_DISP_OFF     0x08U
#define LCD_CMD_DISP_ON      0x0CU
#define LCD_CMD_4BIT_2LINE   0x28U
#define LCD_CMD_DDRAM_ROW0   0x80U
#define LCD_CMD_DDRAM_ROW1   0xC0U

#define LCD_I2C_TIMEOUT_MS   20U

static I2C_HandleTypeDef *g_lcd_bus  = NULL;
static uint16_t           g_lcd_addr = LCD_DEFAULT_ADDR_8BIT;

static void lcd_pulse_nibble(uint8_t high_nibble, uint8_t ctrl_bits) {
    uint8_t base = (uint8_t)((high_nibble & 0xF0U) | LCD_BIT_BACKLIGHT | ctrl_bits);
    uint8_t seq[3] = {
        base,
        (uint8_t)(base | LCD_BIT_EN),
        base
    };
    HAL_I2C_Master_Transmit(g_lcd_bus, g_lcd_addr, seq, 3U, LCD_I2C_TIMEOUT_MS);
}

static void lcd_write_byte(uint8_t byte_val, uint8_t is_data) {
    if (g_lcd_bus == NULL) {
        return;
    }
    uint8_t ctrl = is_data ? LCD_BIT_RS_DATA : 0x00U;
    uint8_t hi   = (uint8_t)((byte_val & 0xF0U) | LCD_BIT_BACKLIGHT | ctrl);
    uint8_t lo   = (uint8_t)(((byte_val << 4) & 0xF0U) | LCD_BIT_BACKLIGHT | ctrl);

    uint8_t burst[6] = {
        hi, (uint8_t)(hi | LCD_BIT_EN), hi,
        lo, (uint8_t)(lo | LCD_BIT_EN), lo
    };
    HAL_I2C_Master_Transmit(g_lcd_bus, g_lcd_addr, burst, 6U, LCD_I2C_TIMEOUT_MS);
}

static void lcd_probe_i2c_address(void) {
    static const uint8_t kCandidateAddrs[] = { 0x21U, 0x27U, 0x3FU };
    for (uint8_t i = 0U; i < (sizeof(kCandidateAddrs) / sizeof(kCandidateAddrs[0])); i++) {
        uint16_t probe = (uint16_t)(kCandidateAddrs[i] << 1);
        if (HAL_I2C_IsDeviceReady(g_lcd_bus, probe, 2U, 10U) == HAL_OK) {
            g_lcd_addr = probe;
            return;
        }
    }
}

void lcd_driver_init(I2C_HandleTypeDef *bus) {
    g_lcd_bus = bus;
    if (g_lcd_bus == NULL) {
        return;
    }

    HAL_Delay(50);
    lcd_probe_i2c_address();

    /* HD44780 4-bit initialization sequence */
    lcd_pulse_nibble(0x30U, 0U); HAL_Delay(5);
    lcd_pulse_nibble(0x30U, 0U); HAL_Delay(5);
    lcd_pulse_nibble(0x30U, 0U); HAL_Delay(1);
    lcd_pulse_nibble(0x20U, 0U); HAL_Delay(1);

    lcd_write_byte(LCD_CMD_4BIT_2LINE, 0U); HAL_Delay(1);
    lcd_write_byte(LCD_CMD_DISP_OFF,   0U); HAL_Delay(1);
    lcd_write_byte(LCD_CMD_CLEAR,      0U); HAL_Delay(2);
    lcd_write_byte(LCD_CMD_ENTRY_INC,  0U); HAL_Delay(1);
    lcd_write_byte(LCD_CMD_DISP_ON,    0U); HAL_Delay(1);
}

void lcd_clear_screen(void) {
    lcd_write_byte(LCD_CMD_CLEAR, 0U);
}

void lcd_goto(uint8_t row, uint8_t col) {
    uint8_t base = (row == 0U) ? LCD_CMD_DDRAM_ROW0 : LCD_CMD_DDRAM_ROW1;
    lcd_write_byte((uint8_t)(base + col), 0U);
}

void lcd_puts(const char *text) {
    if (text == NULL) {
        return;
    }
    while (*text != '\0') {
        lcd_write_byte((uint8_t)(*text++), 1U);
    }
}

void lcd_put_int(int value) {
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "%d", value);
    lcd_puts(tmp);
}
