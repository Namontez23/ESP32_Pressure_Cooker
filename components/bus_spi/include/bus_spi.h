#pragma once
#include "esp_err.h"
#include "driver/spi_master.h"

esp_err_t bus_spi_init(spi_host_device_t host, int sclk, int miso, int mosi);
esp_err_t bus_spi_add_device(spi_host_device_t host, int cs_gpio, int clock_hz, spi_device_handle_t *out);
//--- components/control ---


