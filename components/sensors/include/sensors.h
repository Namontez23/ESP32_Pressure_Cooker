#pragma once
#include "esp_err.h"
#include "driver/spi_master.h"

/* Units */
#define SENS_UNIT_METRIC 0   // kg/cm², °C
#define SENS_UNIT_USCS   1   // psi, °F

/* Global unit selector
 * NOTE: sensors_set_unit() is a no-op; units are selected at compile time
 * via APP_UNITS_SELECTOR in app_pins.h. sensors_get_unit() reflects that.
 */
void sensors_set_unit(int unit);   // SENS_UNIT_METRIC or SENS_UNIT_USCS
int  sensors_get_unit(void);

/* Unit symbols (for UI/telemetry) */
const char *sensors_temp_unit_sym(void);     // "C" or "F"
const char *sensors_press_unit_sym(void);    // "kg/cm2" or "psi"

/* Convenience: read in the currently-selected global unit */
float sensors_read_tc_current(void);         // °C or °F, depending on sensors_get_unit()
float sensors_read_pressure_current(void);   // kg/cm² or psi, depending on sensors_get_unit()

/* Lifecycle */
esp_err_t sensors_init(void);
esp_err_t sensors_attach_tc(spi_device_handle_t dev);  // attach MAX31855 handle

/* Metric-first temperature + USCS accessors */
float sensors_read_tc_c(void);
float sensors_read_tc_f(void);

/* Metric-first pressure + USCS accessors */
float sensors_read_pressure_kgcm2(void);
float sensors_read_pressure_psi(void);

/* Generic unit accessors for UI */
float sensors_read_tc_unit(int unit);        // 0=°C, 1=°F
float sensors_read_pressure_unit(int unit);  // 0=kg/cm², 1=psi

/* Debug helper: returns raw ADC, mV, and volts (no unit conversion). */
esp_err_t sensors_debug_read(int *raw, int *mv, float *volts);

/* Optional aggregated snapshot (caller defines meaning of .pressure units) */
typedef struct {
    float tc_c;       // thermocouple °C
    float pressure;   // caller-defined units (not enforced here)
} sensors_snapshot_t;




