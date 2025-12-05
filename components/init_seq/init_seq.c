#include "init_seq.h"

// GUARD_029_INITSEQ_SCAFFOLD
// GUARD_032_INITSEQ_BRINGUP

#include "esp_err.h"
#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "app_pins.h"
#include "bus_i2c.h"
#include "bus_spi.h"
#include "lcd_hd44780.h"
#include "sensors.h"
#include "control.h"
#include "debug.h"

#include "driver/gpio.h"
#include "driver/i2c.h"

#include <math.h>

static const char *TAG = "INIT";

#if CONFIG_APP_DEV_I2C_SCAN
static void i2c_scan(i2c_port_t port)
{
    DBG_LOG(DBG_I2C, "SCAN", "I2C scan on port %d:", port);

    for (uint8_t addr = 0x03; addr <= 0x77; ++addr) {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd,
                              (addr << 1) | I2C_MASTER_WRITE,
                              true);
        i2c_master_stop(cmd);

        esp_err_t r = i2c_master_cmd_begin(port,
                                           cmd,
                                           pdMS_TO_TICKS(20));
        i2c_cmd_link_delete(cmd);

        if (r == ESP_OK) {
            DBG_LOG(DBG_I2C, "SCAN", " - Found device at 0x%02X", addr);
        }
    }
}
#endif // CONFIG_APP_DEV_I2C_SCAN

esp_err_t init_sequence_run(void)
{
    esp_err_t err;

    // ===== I2C + LCD =====
    ESP_LOGI(TAG, "Init I2C bus...");
    err = bus_i2c_init(APP_I2C_PORT,
                       APP_I2C_SDA,
                       APP_I2C_SCL,
                       APP_I2C_FREQ_HZ);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "bus_i2c_init() failed: %s", esp_err_to_name(err));
        return err;
    }

#if CONFIG_APP_DEV_I2C_SCAN
    i2c_scan(APP_I2C_PORT);
#endif

    ESP_LOGI(TAG, "Init LCD at I2C addr 0x%02X...", APP_LCD_I2C_ADDR);
    if (lcd_init() == ESP_OK) {
        lcd_backlight(true);
        lcd_clear();
        lcd_set_cursor(0, 0);
        lcd_print("LCD OK");
        lcd_set_cursor(1, 0);
        lcd_print("Init sequence...");
    } else {
        ESP_LOGW(TAG,
                 "LCD init failed (address/mapping/contrast?)");
    }

    // ===== SPI + thermocouple wiring =====
    ESP_LOGI(TAG, "Init SPI bus...");
    err = bus_spi_init(APP_SPI_HOST,
                       APP_SPI_SCLK,
                       APP_SPI_MISO,
                       APP_SPI_MOSI);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "bus_spi_init() failed: %s", esp_err_to_name(err));
        return err;
    }

    spi_device_handle_t tc_dev = NULL;
    ESP_LOGI(TAG, "Add thermocouple device on CS=%d...", APP_TC_CS);
    err = bus_spi_add_device(APP_SPI_HOST,
                             APP_TC_CS,
                             1 * 1000 * 1000,
                             &tc_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG,
                 "bus_spi_add_device() failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "Init sensors and attach thermocouple...");
    ESP_ERROR_CHECK(sensors_init());
    sensors_attach_tc(tc_dev);

    // ===== Control outputs (safe defaults) =====
    ESP_LOGI(TAG, "Init control outputs...");
    ESP_ERROR_CHECK(control_init());

    control_set_ssr(false);
    control_set_alarm(false);
    control_motor_forward(false);
    control_motor_reverse(false);

    // ===== Buttons =====
    ESP_LOGI(TAG, "Configure button inputs...");
    gpio_config_t btn_io = {
        .pin_bit_mask = (1ULL << APP_BTN1_GPIO) |
                        (1ULL << APP_BTN2_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = 1,
        .pull_down_en = 0,
        .intr_type    = GPIO_INTR_DISABLE
    };
    gpio_config(&btn_io);

    // ===== Sanity reads =====
    int   adc_raw = 0;
    int   adc_mv  = 0;
    float adc_v   = 0.0f;
    if (DBG_ENABLED(DBG_SENSORS) &&
        sensors_debug_read(&adc_raw, &adc_mv, &adc_v) == ESP_OK) {

        DBG_LOG(DBG_SENSORS,
                "SENS",
                "ADC raw:%4d mv:%4d v:%0.3f",
                adc_raw,
                adc_mv,
                adc_v);
    }

    float t_c = sensors_read_tc_c();
    if (!isnan(t_c)) {
        DBG_LOG(DBG_THERMO,
                "SENS",
                "TC sanity: %0.2f C",
                t_c);
    } else {
        DBG_LOG(DBG_THERMO,
                "SENS",
                "TC sanity: NAN (fault or no probe?)");
    }

    ESP_LOGI(TAG, "Init sequence complete");
    return ESP_OK;
}
//--- components/lcd_hd44780 ---


