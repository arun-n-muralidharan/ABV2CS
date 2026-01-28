#include "lcd_i2c.h"

static I2C_HandleTypeDef *lcd_i2c;

#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE    0x04

static void lcd_write(uint8_t data)
{
    HAL_I2C_Master_Transmit(lcd_i2c, LCD_I2C_ADDR, &data, 1, HAL_MAX_DELAY);
}

static void lcd_pulse(uint8_t data)
{
    lcd_write(data | LCD_ENABLE);
    HAL_Delay(1);
    lcd_write(data & ~LCD_ENABLE);
    HAL_Delay(1);
}

static void lcd_send(uint8_t data, uint8_t mode)
{
    uint8_t high = mode | (data & 0xF0) | LCD_BACKLIGHT;
    uint8_t low  = mode | ((data << 4) & 0xF0) | LCD_BACKLIGHT;

    lcd_pulse(high);
    lcd_pulse(low);
}

static void lcd_cmd(uint8_t cmd)
{
    lcd_send(cmd, 0x00);
}

static void lcd_data(uint8_t data)
{
    lcd_send(data, 0x01);
}

void LCD_Init(I2C_HandleTypeDef *hi2c)
{
    lcd_i2c = hi2c;
    HAL_Delay(50);
    lcd_cmd(0x33);
    lcd_cmd(0x32);
    lcd_cmd(0x28);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
    lcd_cmd(0x01);
    HAL_Delay(5);
}

void LCD_Clear(void)
{
    lcd_cmd(0x01);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t addr = (row == 0) ? 0x80 : 0xC0;
    lcd_cmd(addr + col);
}

void LCD_Print(char *str)
{
    while (*str)
        lcd_data(*str++);
}
