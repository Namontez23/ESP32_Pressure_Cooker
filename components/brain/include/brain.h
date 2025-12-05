#pragma once
#include "esp_err.h"
#include <stdbool.h>

/* Phase 1 scaffolding: declarations only; not used by app_main yet.
* Brain will own SSR/actuator decisions in Phase 2+; alarm stays OFF for now.
*/

esp_err_t brain_init(void);
esp_err_t brain_task_start(void);

/* Read-only view for UI/telemetry once wired (Phase 2). */
bool brain_get_ssr(void);

//--- components/bus_i2c ---




