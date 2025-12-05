#include "bus_spi.h"
#include "esp_log.h"

static const char *TAG __attribute__((unused)) = "bus_spi";

esp_err_t bus_spi_init(spi_host_device_t host, int sclk, int miso, int mosi) {
    spi_bus_config_t cfg = {
        .sclk_io_num = sclk,
        .mosi_io_num = mosi,
        .miso_io_num = miso,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };
    return spi_bus_initialize(host, &cfg, SPI_DMA_CH_AUTO);
}
esp_err_t bus_spi_add_device(spi_host_device_t host, int cs_gpio, int clock_hz, spi_device_handle_t *out) {
    spi_device_interface_config_t dev = {
        .clock_speed_hz = clock_hz,
        .mode = 0,
        .spics_io_num = cs_gpio,
        .queue_size = 2
    };
    return spi_bus_add_device(host, &dev, out);
}




