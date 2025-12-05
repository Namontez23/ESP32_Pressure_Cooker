


#pragma once
#include "esp_err.h"
#include <stdarg.h>
#include <stdbool.h>

esp_err_t lcd_init(void);
void      lcd_clear(void);
void      lcd_set_cursor(int row, int col);
void      lcd_write_char(char c);
void      lcd_print(const char *s);
void      lcd_printf(const char *fmt, ...);
void      lcd_backlight(bool on);



