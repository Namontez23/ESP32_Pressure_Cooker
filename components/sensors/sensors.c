#include "sensors.h"
#include "app_pins.h"
#include "esp_log.h"
#include "esp_err.h"
#include "debug.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "tc_max31855.h"
#include <math.h>  // NAN, isnan

#ifndef C_TO_F
#define C_TO_F(c)   ((c) * 9.0f / 5.0f + 32.0f)
#endif

// Compile-time policy from app_pins.h
static inline int current_unit(void) {
    return (APP_DEFAULT_UNITS == APP_UNITS_USCS) ? SENS_UNIT_USCS : SENS_UNIT_METRIC;
}

static const char *TAG __attribute__((unused)) = "sensors";

static adc_oneshot_unit_handle_t s_adc1 = NULL;
static adc_cali_handle_t         s_cali = NULL;

/* Optional: MAX31855 device handle for temp reads (attach from app_main) */
static spi_device_handle_t       s_tc   = NULL;

/* Public: allow app to attach the MAX31855 handle here */
esp_err_t sensors_attach_tc(spi_device_handle_t dev)
{
    s_tc = dev;
    return (s_tc != NULL) ? ESP_OK : ESP_ERR_INVALID_ARG;
}

esp_err_t sensors_init(void)
{
    // --- ADC1 (oneshot) setup ---
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT_1,
    #if ESP_IDF_VERSION_MAJOR >= 5
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    #endif
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &s_adc1));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten    = APP_PRESSURE_ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc1, APP_PRESSURE_ADC_CH, &chan_cfg));

    // --- Optional calibration handle (if supported by this target/IDF) ---
#if defined(ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED)
    adc_cali_line_fitting_config_t cali_cfg = {
        .unit_id      = ADC_UNIT_1,
        .atten        = APP_PRESSURE_ADC_ATTEN,
        .bitwidth     = ADC_BITWIDTH_12,
        .default_vref = 1100,
    };
    if (adc_cali_create_scheme_line_fitting(&cali_cfg, &s_cali) != ESP_OK) s_cali = NULL;
#elif defined(ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED)
    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id  = ADC_UNIT_1,
        .atten    = APP_PRESSURE_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_12,
    };
    if (adc_cali_create_scheme_curve_fitting(&cali_cfg, &s_cali) != ESP_OK) s_cali = NULL;
#else
    s_cali = NULL;
#endif

    return ESP_OK;
}

static inline float adc_read_volts(void)
{
    const int N = 8;
    int raw = 0, sum = 0;
    for (int i = 0; i < N; ++i) { adc_oneshot_read(s_adc1, APP_PRESSURE_ADC_CH, &raw); sum += raw; }
    raw = sum / N;

    int mv = 0; float volts = 0.0f;
    if (s_cali && adc_cali_raw_to_voltage(s_cali, raw, &mv) == ESP_OK) volts = mv / 1000.0f;
    else volts = (3.3f * raw) / 4095.0f; // fallback

    return volts;
}

/* volts -> kg/cm² (metric-centered mapping) */
static inline float map_voltage_to_kgcm2(float v)
{
    float ratio = (v - APP_PRESSURE_V_PIN_MIN) / (APP_PRESSURE_V_PIN_MAX - APP_PRESSURE_V_PIN_MIN);
    if (ratio < 0.0f)      ratio = 0.0f;
    else if (ratio > 1.0f) ratio = 1.0f;
    return APP_PRESSURE_P_MIN_KGCM2 + ratio * (APP_PRESSURE_P_MAX_KGCM2 - APP_PRESSURE_P_MIN_KGCM2);
}

/* ===== Metric-first pressure ===== */
float sensors_read_pressure_kgcm2(void)
{
    return map_voltage_to_kgcm2(adc_read_volts());
}

/* ===== USCS pressure (derived) ===== */
float sensors_read_pressure_psi(void)
{
    return sensors_read_pressure_kgcm2() * KGCM2_TO_PSI;
}

/* ===== Thermocouple reads (metric-first + USCS) ===== */
float sensors_read_tc_c(void)
{
    if (!s_tc) return NAN;
    tc_reading_t tr = {0};
    if (tc_max31855_read(s_tc, &tr) != ESP_OK) return NAN;
    if (tr.fault) return NAN;
    return tr.tc_celsius;             // metric source of truth
}

float sensors_read_tc_f(void)
{
    float c = sensors_read_tc_c();
    if (isnan(c)) return NAN;
    return C_TO_F(c);
}

/* ===== Generic unit accessors for the UI layer =====
   unit = 0 -> metric (kg/cm², °C)
   unit = 1 -> USCS   (psi, °F)
*/
float sensors_read_pressure_unit(int unit)
{
    if (unit == 1) return sensors_read_pressure_psi();
    return sensors_read_pressure_kgcm2();
}

float sensors_read_tc_unit(int unit)
{
    if (unit == 1) return sensors_read_tc_f();
    return sensors_read_tc_c();
}

/* ===== Debug helper (unchanged API) ===== */
esp_err_t sensors_debug_read(int *raw_out, int *mv_out, float *volts_out)
{
    if (!s_adc1) return ESP_FAIL;

    const int N = 8;
    int raw = 0, sum = 0;
    for (int i = 0; i < N; ++i) { adc_oneshot_read(s_adc1, APP_PRESSURE_ADC_CH, &raw); sum += raw; }
    raw = sum / N;

    int milliv = 0; float v = 0.0f;
    if (s_cali && adc_cali_raw_to_voltage(s_cali, raw, &milliv) == ESP_OK) v = milliv / 1000.0f;
    else v = (3.3f * raw) / 4095.0f;

    DBG_LOG(DBG_SENSORS, "SENS", "ADC raw=%d mv=%d v=%.3f", raw, milliv, v);
    if (raw_out)    *raw_out   = raw;
    if (mv_out)     *mv_out    = milliv;
    if (volts_out)  *volts_out = v;
    return ESP_OK;
}

void sensors_set_unit(int unit) {
    (void)unit; // no-op: units are compile-time via APP_DEFAULT_UNITS
}
int  sensors_get_unit(void) {
    return current_unit();
}

const char *sensors_temp_unit_sym(void)  {
    return (current_unit() == SENS_UNIT_USCS) ? "F" : "C";
}
const char *sensors_press_unit_sym(void) {
    return (current_unit() == SENS_UNIT_USCS) ? "psi" : "ksc"; // ksc is shorthand for kg/cm2
}

float sensors_read_tc_current(void) {
    return (current_unit() == SENS_UNIT_USCS) ? sensors_read_tc_f()
                                              : sensors_read_tc_c();
}
float sensors_read_pressure_current(void) {
    return (current_unit() == SENS_UNIT_USCS) ? sensors_read_pressure_psi()
                                              : sensors_read_pressure_kgcm2();
}
//--- components/tc_max31855 ---



