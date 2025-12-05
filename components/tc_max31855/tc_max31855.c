#include "tc_max31855.h"
#include <string.h>
#include <math.h>

esp_err_t tc_max31855_read(spi_device_handle_t dev, tc_reading_t *out) {
    if (!dev || !out) return ESP_ERR_INVALID_ARG;

    memset(out, 0, sizeof(*out));

    uint32_t raw_be = 0; // what comes over SPI
    spi_transaction_t t = {
        .length   = 32,
        .rxlength = 32,
        .rx_buffer = &raw_be
    };
    esp_err_t err = spi_device_transmit(dev, &t);
    if (err != ESP_OK) return err;

    // MAX31855 is MSB-first; swap to native
    uint32_t raw = __builtin_bswap32(raw_be);
    out->raw = raw;

    // Fault summary + specific bits
    out->fault = (raw & 0x00010000u) != 0;
    out->scv   = (raw & 0x00000004u) != 0;
    out->scg   = (raw & 0x00000002u) != 0;
    out->oc    = (raw & 0x00000001u) != 0;

    // Thermocouple temperature: bits [31:18], signed 14-bit, 0.25°C/LSB
    int16_t tc14 = (int16_t)((raw >> 18) & 0x3FFF);
    if (tc14 & 0x2000) tc14 |= 0xC000; // sign-extend
    out->tc_celsius = out->fault ? NAN : (tc14 * 0.25f);

    // Cold-junction temperature: bits [15:4], signed 12-bit, 0.0625°C/LSB
    int16_t cj12 = (int16_t)((raw >> 4) & 0x0FFF);
    if (cj12 & 0x0800) cj12 |= 0xF000; // sign-extend
    out->cj_celsius = cj12 * 0.0625f;

    return ESP_OK; // SPI read succeeded; faults are reported via fields
}
//--- components/ui ---


