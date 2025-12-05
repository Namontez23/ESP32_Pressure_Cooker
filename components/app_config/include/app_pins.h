#pragma once
#include "sdkconfig.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/spi_master.h"

// ====================== I2C (LCD backpack) ======================
#ifndef APP_I2C_PORT
#define APP_I2C_PORT        I2C_NUM_0
#endif
#ifndef APP_I2C_SDA
#define APP_I2C_SDA         21
#endif
#ifndef APP_I2C_SCL
#define APP_I2C_SCL         22
#endif

// Prefer Kconfig, fall back to 400 kHz
#ifndef APP_I2C_FREQ_HZ
# ifdef CONFIG_APP_I2C_FREQ_HZ
#  define APP_I2C_FREQ_HZ   CONFIG_APP_I2C_FREQ_HZ
# else
#  define APP_I2C_FREQ_HZ   400000
# endif
#endif

// LCD I2C address (Kconfig override if set)
#ifndef APP_LCD_I2C_ADDR
# ifdef CONFIG_APP_LCD_I2C_ADDR
#  define APP_LCD_I2C_ADDR  CONFIG_APP_LCD_I2C_ADDR
# else
#  define APP_LCD_I2C_ADDR  0x27   // common; some boards use 0x3F
# endif
#endif

// ====================== Units policy (global default) ======================
typedef enum { APP_UNITS_METRIC = 0, APP_UNITS_USCS = 1 } app_units_t;

/* Flip this to choose build-time default:
 *   0 = Metric (kg/cm2, °C)
 *   1 = USCS   (psi, °F)
 */
#ifndef APP_UNITS_SELECTOR
#define APP_UNITS_SELECTOR 1   // <-- set to 1 for USCS
#endif

// Derived compile-time default used everywhere
#define APP_DEFAULT_UNITS ((APP_UNITS_SELECTOR)==1 ? APP_UNITS_USCS : APP_UNITS_METRIC)

// ====================== SPI (MAX31855) ==========================
#ifndef APP_SPI_HOST
#define APP_SPI_HOST        SPI2_HOST   // aka HSPI on many boards
#endif
#ifndef APP_SPI_SCLK
#define APP_SPI_SCLK        18
#endif
#ifndef APP_SPI_MISO
#define APP_SPI_MISO        19
#endif
#ifndef APP_SPI_MOSI
#define APP_SPI_MOSI        23
#endif
#ifndef APP_TC_CS
#define APP_TC_CS           27          // thermocouple CS
#endif

// ====================== Pressure Sensor (ADC1) ==================
// Electrical calibration: pin-level voltage span after your 2/3 divider
#ifndef APP_PRESSURE_ADC_CH
#define APP_PRESSURE_ADC_CH     ADC_CHANNEL_4      // GPIO32
#endif
#ifndef APP_PRESSURE_ADC_ATTEN
#define APP_PRESSURE_ADC_ATTEN  ADC_ATTEN_DB_12    // up to ~3.6V
#endif

#ifndef APP_PRESSURE_V_PIN_MIN
#define APP_PRESSURE_V_PIN_MIN  0.334f             // V at 0 kg/cm²
#endif
#ifndef APP_PRESSURE_V_PIN_MAX
#define APP_PRESSURE_V_PIN_MAX  2.997f             // V at full-scale
#endif

// ---- Units & conversions (metric-centered) ----
#ifndef KGCM2_TO_PSI
#define KGCM2_TO_PSI  14.223343f
#endif
#ifndef PSI_TO_KGCM2
#define PSI_TO_KGCM2  (1.0f / KGCM2_TO_PSI)
#endif

// Metric-centered mechanical calibration (used in sensors.c mapping)
// If your transducer full-scale changes, only tweak MAX here.
#ifndef APP_PRESSURE_P_MIN_KGCM2
#define APP_PRESSURE_P_MIN_KGCM2   0.0f
#endif
#ifndef APP_PRESSURE_P_MAX_KGCM2
#define APP_PRESSURE_P_MAX_KGCM2   2.10f   // (~30 psi), metric is source of truth
#endif

// Optional USCS view (derived from metric; not used by sensors unless you choose)

 // ====================== Safety limits for control logic =====================
// NOTE_FOR_FUTURE_PID:
//   These are *control/safety* limits, not sensor calibration.
//   brain_step_once() uses them to decide whether heat is allowed.
//   Sensor mapping (V -> kg/cm2) is still defined by APP_PRESSURE_P_* above.

#ifndef APP_MAX_PRESSURE_KGCM2
// ~20 psi safety ceiling for this build (1.41 kg/cm2 ~ 20 psi)
#define APP_MAX_PRESSURE_KGCM2   1.41f
#endif

#ifndef APP_MAX_TEMP_C
// Hard ceiling for control logic (pre-PID). Default ~ 20 psi boiling water.
#define APP_MAX_TEMP_C           125.0f
#endif

// TODO_FUTURE_PID:
//   If you later tune these from Kconfig or profiles (e.g. "PCO_OK", "CAN_OK"),
//   update brain_step_once() to use that policy and then trim this comment once
//   the safety story is stable.

// GUARD_033_SAFETY_LIMITS_H

#ifndef APP_PRESSURE_P_MIN_PSI
#define APP_PRESSURE_P_MIN_PSI     (APP_PRESSURE_P_MIN_KGCM2 * KGCM2_TO_PSI)
#endif
#ifndef APP_PRESSURE_P_MAX_PSI
#define APP_PRESSURE_P_MAX_PSI     (APP_PRESSURE_P_MAX_KGCM2 * KGCM2_TO_PSI)
#endif

// ---- Temperature conversions (metric-first) ----
#ifndef C_TO_F
#define C_TO_F(c)   ((c) * 9.0f / 5.0f + 32.0f)
#endif
#ifndef F_TO_C
#define F_TO_C(f)   (((f) - 32.0f) * 5.0f / 9.0f)
#endif

// ====================== Outputs ================================
#ifndef APP_SSR_GPIO
#define APP_SSR_GPIO        13
#endif
#ifndef APP_MOTOR_FWD_GPIO
#define APP_MOTOR_FWD_GPIO  25   // your wiring: FWD line
#endif
#ifndef APP_MOTOR_REV_GPIO
#define APP_MOTOR_REV_GPIO  26   // your wiring: REV line
#endif
#ifndef APP_ALARM_GPIO
#define APP_ALARM_GPIO      17
#endif

// Output polarity (1 = active-high module, 0 = active-low module)
#ifndef APP_SSR_ACTIVE_HIGH
#define APP_SSR_ACTIVE_HIGH    1
#endif
#ifndef APP_ALARM_ACTIVE_HIGH
#define APP_ALARM_ACTIVE_HIGH  1
#endif

// ====================== Buttons ================================
#ifndef APP_BTN1_GPIO
#define APP_BTN1_GPIO       14   // to GND; internal pull-up enabled in code
#endif
#ifndef APP_BTN2_GPIO
#define APP_BTN2_GPIO       33
#endif

// Button/actuation behavior feature flags
#ifndef APP_JOG_ENABLED
#define APP_JOG_ENABLED             0   // keep 0; flip to 1 when you want long-hold jog
#endif
#ifndef APP_BTN_LONG_MS
#define APP_BTN_LONG_MS             800 // long-press threshold for jog (if enabled)
#endif
#ifndef APP_ALLOW_ESTOP_DURING_AUTO
#define APP_ALLOW_ESTOP_DURING_AUTO 1   // both buttons held -> E-STOP during AUTO
#endif

// ====================== Actuator Timing (ms) ====================
// Watchdog caps total motion; EXT/RET are phase targets for AUTO cycle.
#ifndef APP_ACTUATOR_DEADTIME_MS
#define APP_ACTUATOR_DEADTIME_MS  200     // direction-change blanking
#endif
#ifndef APP_ACTUATOR_MAXRUN_MS
#define APP_ACTUATOR_MAXRUN_MS    22000   // hard cap for any leg
#endif
#ifndef APP_ACT_EXTEND_MS
#define APP_ACT_EXTEND_MS         10000   // AUTO phase 1
#endif
#ifndef APP_ACT_RETRACT_MS
#define APP_ACT_RETRACT_MS        10000   // AUTO phase 2
#endif
// GUARD_027_TIMING_DEFAULTS

// ====================== Light sanity checks =====================
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
_Static_assert(APP_PRESSURE_V_PIN_MAX > APP_PRESSURE_V_PIN_MIN,
               "APP_PRESSURE_V_PIN_MAX must be > APP_PRESSURE_V_PIN_MIN");
#endif




