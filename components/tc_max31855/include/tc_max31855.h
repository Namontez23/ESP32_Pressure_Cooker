#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "driver/spi_master.h"
#include "esp_err.h"

typedef struct {
    uint32_t raw;        // full 32-bit frame, MSB..LSB after swap
    float    tc_celsius; // thermocouple temperature (°C), NAN if fault
    float    cj_celsius; // cold-junction temperature (°C)
    bool     fault;      // any fault bit set
    bool     oc;         // open circuit
    bool     scg;        // short to GND
    bool     scv;        // short to VCC
} tc_reading_t;

esp_err_t tc_max31855_read(spi_device_handle_t dev, tc_reading_t *out);




