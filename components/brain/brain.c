#include "brain.h"

// GUARD_029_BRAIN_SCAFFOLD
// GUARD_032_BRAIN_PHASE1_SSR_ONLY

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sensors.h"
#include "control.h"

#include "app_pins.h"  // GUARD_033_BRAIN_INCLUDE_APP_PINS

#include "debug.h"

#include <math.h>
#include <stdbool.h>

/*
 * NOTE FOR FUTURE PID IMPLEMENTATION:
 *
 * This file is the home for temperature/pressure control and safety policy.
 * PID / bang-bang / safety cut-outs should live here, NOT in app_main() or UI.
 *
 * Brain decides:
 *   - When heat is allowed (SSR).
 *   - When/if the alarm should assert (over-temp, over-pressure, sensor fault).
 *   - Later: how/when to move the actuator.
 *
 * All decisions should be based on:
 *   - Metric readings from sensors (C, ksc, etc.).
 *   - Internal state (phase of run, timers, etc.).
 *
 * Sensor NAN or obviously invalid readings must always result in a safe state:
 *   - Heater off.
 *   - Alarm possibly ON (future work).
 */

#ifndef HEAT_ENABLE
#define HEAT_ENABLE 0
#endif

static bool s_ssr = false;

static void brain_step_once(void)
{
    // GUARD_033_BRAIN_SAFETY_LIMITS
    /*
     * NOTE_FOR_FUTURE_PID:
     *   This is the ONLY place that should combine sensor readings
     *   (temperature + pressure) and decide heater/alarm state.
     *
     * TODO_FUTURE_PID:
     *   Replace this conservative pre-PID gate with real PID +
     *   safety rules, then remove this note.
     */

    // Metric-first readings; pressure is currently used only for a hard safety ceiling.
    float t_c  = sensors_read_tc_c();
    float p_kg = sensors_read_pressure_kgcm2();

    bool have_temp  = !isnan(t_c);
    bool allow_heat = false;

    // ---- Temperature gate ----
    if (have_temp) {
        // Conservative pre-PID window:
        //   - Ignore <= 0 °C (sensor noise / unplugged)
        //   - Hard ceiling at APP_MAX_TEMP_C (default 125 °C ~ 20 psi boiling water)
        if (t_c > 0.0f && t_c < APP_MAX_TEMP_C) {
            allow_heat = true;
        }
    }

    // ---- Pressure gate (safety ceiling) ----
    /*
     * NOTE_FOR_FUTURE_PID:
     *   In the pre-PID phase we apply a simple pressure ceiling:
     *     - If pressure is NAN (sensor not trusted) → no heat.
     *     - If pressure >= APP_MAX_PRESSURE_KGCM2 → no heat.
     *
     * TODO_FUTURE_PID:
     *   Replace this with a richer safety policy (e.g. soft warning band,
     *   hard cut-out, hysteresis) once PID/safety logic is implemented.
     */
    bool have_press = !isnan(p_kg);

    if (!have_press) {
        // If we cannot trust the pressure reading, fail safe.
        allow_heat = false;
    } else {
        if (p_kg >= APP_MAX_PRESSURE_KGCM2) {
            allow_heat = false;
        }
    }

#if HEAT_ENABLE
    // When HEAT_ENABLE=1, SSR follows the conservative allow_heat window.
    s_ssr = allow_heat;
#else
    // Pre-PID phase: heater is globally disabled regardless of allow_heat.
    (void)allow_heat;   // keep variable "used" so we do not get -Wunused-but-set-variable
    s_ssr = false;
#endif

    control_set_ssr(s_ssr);

    // Alarm remains fully managed by future PID / safety logic.
    // TODO_FUTURE_PID:
    //   When safety rules are implemented, call control_set_alarm(...)
    //   from here based on over-temp / over-pressure / sensor faults.
}
esp_err_t brain_init(void)
{
    s_ssr = false;

    // Ensure physical outputs start from a safe state.
    control_set_ssr(false);
    control_set_alarm(false);

    return ESP_OK;
}

static void brain_task(void *arg)
{
    (void)arg;

    for (;;) {
        brain_step_once();
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

esp_err_t brain_task_start(void)
{
    brain_init();

    BaseType_t ok = xTaskCreatePinnedToCore(
        brain_task,
        "brain",
        4096,
        NULL,
        9,
        NULL,
        tskNO_AFFINITY
    );

    return (ok == pdPASS) ? ESP_OK : ESP_FAIL;
}

bool brain_get_ssr(void)
{
    return s_ssr;
}




