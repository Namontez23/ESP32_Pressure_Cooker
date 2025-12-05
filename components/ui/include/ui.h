// components/ui/include/ui.h
#pragma once
#include "esp_err.h"
#include <stdbool.h>

esp_err_t ui_init(void);

/* New minimal API: UI pulls values & units itself */
void ui_draw_status(bool ssr_on, bool fwd, bool rev);

/* Explicit unitful variant (kept for direct calls if needed) */
void ui_show_status_units(float temp_val, float pressure_val, int unit,
                          bool ssr_on, bool fwd, bool rev);

/* Runtime helper: UI pulls sensors + brain/actuator state itself */
void ui_draw_status_runtime(void);   // <-- ADD THIS
