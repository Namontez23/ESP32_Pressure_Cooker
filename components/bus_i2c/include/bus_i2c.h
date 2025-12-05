#pragma once
#include "esp_err.h"
#include "driver/i2c.h"
esp_err_t bus_i2c_init(i2c_port_t port, int sda, int scl, uint32_t freq_hz);
esp_err_t bus_i2c_write(i2c_port_t port, uint8_t addr, const uint8_t *data, size_t len, TickType_t to_ticks);
esp_err_t bus_i2c_write_byte(i2c_port_t port, uint8_t addr, uint8_t byte, TickType_t to_ticks);
//--- components/bus_spi ---


