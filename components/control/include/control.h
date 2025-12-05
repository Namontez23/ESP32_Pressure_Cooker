#pragma once
#include "esp_err.h"
#include <stdbool.h>

esp_err_t control_init(void);
void      control_set_ssr(bool on);
void      control_motor_forward(bool on); // mutually exclusive with reverse
void      control_motor_reverse(bool on);
void      control_set_alarm(bool on);     // NEW
bool      control_get_ssr(void);          // NEW helper for logging
bool      control_get_alarm(void);        // NEW helper for logging
//--- components/init_seq ---


