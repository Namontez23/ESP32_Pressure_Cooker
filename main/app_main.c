#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "debug.h"
#include "init_seq.h"
#include "ui.h"
#include "brain.h"
#include "actuator.h"
#include "app_pins.h"
#include "driver/gpio.h"
#include "bus_i2c.h"
#include "lcd_hd44780.h"

static const char *TAG = "APP";

// Set this to 1 to run bare LCD test, 0 to run normal init_seq path
#define APP_LCD_BARE_TEST   1

void app_main(void)
{
    // ===== Debug mask =====
    debug_init_default();
#if DEV_FORCE_ALL_DBG
    g_dbg_mask = DBG_ALL;
#endif
    ESP_LOGI(TAG, "dbg_mask=0x%08X (GLOBAL=%d)",
             (unsigned)g_dbg_mask, (int)DEBUG_GLOBAL_ON);

#if APP_LCD_BARE_TEST
    ESP_LOGI(TAG, "=== BARE LCD TEST MODE (no init_seq, no sensors, no tasks) ===");

    // --- I2C init (direct) ---
    ESP_LOGI(TAG, "Init I2C port=%d SDA=%d SCL=%d freq=%u",
             APP_I2C_PORT, APP_I2C_SDA, APP_I2C_SCL, (unsigned)APP_I2C_FREQ_HZ);

    ESP_ERROR_CHECK(bus_i2c_init(APP_I2C_PORT,
                                 APP_I2C_SDA,
                                 APP_I2C_SCL,
                                 APP_I2C_FREQ_HZ));

    ESP_LOGI(TAG, "Init LCD at I2C addr 0x%02X...", APP_LCD_I2C_ADDR);
    esp_err_t le = lcd_init();
    ESP_LOGI(TAG, "lcd_init() -> %s", esp_err_to_name(le));
    if (le != ESP_OK) {
        ESP_LOGE(TAG, "LCD init failed in bare test; aborting loop.");
        while (1) {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    lcd_backlight(true);
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print("LCD BARE TEST");
    lcd_set_cursor(1, 0);
    lcd_print("0123456789ABCDEF");

    uint32_t ctr = 0;
    ESP_LOGI(TAG, "Entering bare LCD loop...");
    for (;;) {
        lcd_clear();
        lcd_set_cursor(0, 0);
        lcd_printf("LCD TEST %04u", (unsigned)ctr);
        lcd_set_cursor(1, 0);
        lcd_print("0123456789ABCDEF");
        ctr++;
        vTaskDelay(pdMS_TO_TICKS(500));
    }

#else
    // ===== Normal path with init_seq + UI + tasks =====
    ESP_LOGI(TAG, "Running init_sequence_run()...");
    ESP_ERROR_CHECK(init_sequence_run());
    ESP_LOGI(TAG, "init_sequence_run() complete");

    // ===== UI: assume LCD is already initialised by init_seq =====
    ESP_LOGI(TAG, "Init UI wrapper...");
    ESP_ERROR_CHECK(ui_init());

    // ===== Start background control tasks =====
    ESP_LOGI(TAG, "Starting brain + actuator tasks...");
    ESP_ERROR_CHECK(brain_task_start());
    ESP_ERROR_CHECK(actuator_task_start());

    ESP_LOGI(TAG, "Entering main UI loop...");

    for (;;) {
        ui_draw_status_runtime();

        if (DBG_ENABLED(DBG_BUTTONS)) {
            int b1 = gpio_get_level(APP_BTN1_GPIO);
            int b2 = gpio_get_level(APP_BTN2_GPIO);
            DBG_LOG(DBG_BUTTONS, "BTN", "BTN1:%d BTN2:%d", b1, b2);
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
#endif
}
