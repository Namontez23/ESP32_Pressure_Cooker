


#include "lcd_hd44780.h"
#include "bus_i2c.h"
#include "app_pins.h"
#include "debug.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include <stdio.h>
#include <string.h>

// PCF8574 bit map (common variant):
// P0=RS, P1=RW(0), P2=EN, P3=BL, P4=D4, P5=D5, P6=D6, P7=D7
#define RS (1<<0)
#define EN (1<<2)
#define BL (1<<3)

static const char *TAG __attribute__((unused)) = "lcd";
static bool s_backlight = true;
static bool s_ready = false;   // becomes true only after successful init

// ---------- Low-level helpers (return errors, never abort) ----------
static esp_err_t write_pcf(uint8_t data) {
    if (s_backlight) data |= BL;
    esp_err_t err = bus_i2c_write_byte(APP_I2C_PORT,
                                       APP_LCD_I2C_ADDR,
                                       data,
                                       pdMS_TO_TICKS(20));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "write_pcf(0x%02X) -> %s",
                 data, esp_err_to_name(err));
    }
    return err;
}

static esp_err_t strobe(uint8_t data) {
    esp_err_t err = write_pcf(data | EN);
    if (err != ESP_OK) return err;
    esp_rom_delay_us(500);
    return write_pcf(data & ~EN);
}

static esp_err_t write4(uint8_t nibble, uint8_t rs) {
    uint8_t data = (nibble & 0xF0) | (rs ? RS : 0);
    esp_err_t err = write_pcf(data);
    if (err != ESP_OK) return err;
    return strobe(data);
}

static esp_err_t cmd(uint8_t c) {
    esp_err_t err;
    ESP_LOGD(TAG, "cmd 0x%02X", c);

    if ((err = write4(c & 0xF0, 0)) != ESP_OK) return err;
    if ((err = write4((c << 4) & 0xF0, 0)) != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(2));
    return ESP_OK;
}

static esp_err_t data(uint8_t d) {
    esp_err_t err;
    ESP_LOGD(TAG, "data 0x%02X ('%c')", d, (d >= 32 && d <= 126) ? d : '.');

    if ((err = write4(d & 0xF0, 1)) != ESP_OK) return err;
    if ((err = write4((d << 4) & 0xF0, 1)) != ESP_OK) return err;
    return ESP_OK;
}


// ---------- Public API ----------
esp_err_t lcd_init(void) {
    s_ready = false;

    // 4-bit init sequence (per HD44780 spec for I2C expanders)
    vTaskDelay(pdMS_TO_TICKS(50));                     // power-on wait
    if (write4(0x30, 0) != ESP_OK) return ESP_FAIL;
    vTaskDelay(pdMS_TO_TICKS(5));
    if (write4(0x30, 0) != ESP_OK) return ESP_FAIL;
    esp_rom_delay_us(200);
    if (write4(0x30, 0) != ESP_OK) return ESP_FAIL;
    esp_rom_delay_us(200);
    if (write4(0x20, 0) != ESP_OK) return ESP_FAIL;    // set 4-bit

    if (cmd(0x28) != ESP_OK) return ESP_FAIL;          // function set: 4-bit, 2 lines, 5x8
    if (cmd(0x08) != ESP_OK) return ESP_FAIL;          // display off
    if (cmd(0x01) != ESP_OK) return ESP_FAIL;          // clear
    vTaskDelay(pdMS_TO_TICKS(2));
    if (cmd(0x06) != ESP_OK) return ESP_FAIL;          // entry mode: increment
    if (cmd(0x0C) != ESP_OK) return ESP_FAIL;          // display on, cursor off

    s_ready = true;
    return ESP_OK;
}

void lcd_clear(void) {
    if (!s_ready) return;
    if (cmd(0x01) == ESP_OK) vTaskDelay(pdMS_TO_TICKS(2));
}

void lcd_set_cursor(int row, int col) {
    if (!s_ready) return;
    DBG_LOG(DBG_UI, "LCD", "cursor row=%d col=%d", row, col);
    static const uint8_t base[] = {0x00, 0x40, 0x14, 0x54}; // supports 20x4 mapping
    uint8_t addr = base[row & 0x03] + (uint8_t)col;
    (void)cmd(0x80 | addr);
}

void lcd_write_char(char c) {
    if (!s_ready) return;
    (void)data((uint8_t)c);
}

void lcd_print(const char *s) {
    if (!s_ready || !s) return;
    while (*s) lcd_write_char(*s++);
}

void lcd_printf(const char *fmt, ...) {
    if (!s_ready || !fmt) return;
    char buf[64];
    va_list ap; 
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    // <-- correct order
    va_end(ap);
    DBG_LOG(DBG_UI, "LCD", "printf \"%s\"", buf);
    lcd_print(buf);
}

void lcd_backlight(bool on) {
    s_backlight = on;
    // Try to push the new BL state even if not fully ready; ignore errors.
    (void)write_pcf(on ? BL : 0);
}



