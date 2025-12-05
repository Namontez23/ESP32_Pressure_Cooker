#include "bus_i2c.h"
#include "esp_log.h"

static const char *TAG __attribute__((unused)) = "bus_i2c";

esp_err_t bus_i2c_init(i2c_port_t port, int sda, int scl, uint32_t freq_hz) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = freq_hz
    };
    ESP_ERROR_CHECK(i2c_param_config(port, &conf));
    return i2c_driver_install(port, conf.mode, 0, 0, 0);
}

esp_err_t bus_i2c_write(i2c_port_t port, uint8_t addr, const uint8_t *data, size_t len, TickType_t to) {
    return i2c_master_write_to_device(port, addr, data, len, to);
}

esp_err_t bus_i2c_write_byte(i2c_port_t port, uint8_t addr, uint8_t byte, TickType_t to) {
    return bus_i2c_write(port, addr, &byte, 1, to);
}




