#pragma once

#include "esp_err.h"

/*
 * init_seq: single entrypoint for one-time hardware bring-up.
 *
 * Responsibilities:
 *   - Configure I2C + LCD.
 *   - Configure SPI + thermocouple device and attach it to `sensors`.
 *   - Initialize sensors and control outputs to a safe default state.
 *   - Configure button GPIO inputs.
 *   - Perform small "sanity" reads of ADC/thermocouple for debug logging.
 *
 * Non-goals:
 *   - No PID or run-mode decisions.
 *   - No long-running loops.
 *   - No UI beyond short "boot" messages.
 */
esp_err_t init_sequence_run(void);




