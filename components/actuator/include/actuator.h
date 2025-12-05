#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

typedef enum {
    ACT_IDLE = 0,
    ACT_MOVING_FWD,     // FWD = retract (GPIO25)
    ACT_MOVING_REV,     // REV = extend  (GPIO26)
    ACT_DEADTIME,
    ACT_AUTO_EXTEND,    // flip cycle phase 1
    ACT_AUTO_RETRACT    // flip cycle phase 2
} act_state_t;

typedef struct {
    act_state_t state;
    bool fwd_on;
    bool rev_on;
    uint32_t run_ms;        // current leg elapsed
    uint32_t last_dt_ms;    // last completed leg ms
} act_status_t;

// status helpers
bool actuator_is_auto_running(void);
bool actuator_is_busy(void);
// lifecycle
esp_err_t actuator_init(void);

// immediate commands
void actuator_estop(void);
void actuator_stop(void);

// jog (button long-hold uses these)
void actuator_jog_fwd_start(void);  // retract
void actuator_jog_rev_start(void);  // extend

// flip-switch: fully extend, then fully retract, time-based
void actuator_flip_switch(void);

// tick/state (call every ~20 ms from task)
void actuator_tick_20ms(void);
void actuator_get_status(act_status_t *out);

// background task (buttons: long-hold jog; both-hold = E-STOP)
esp_err_t actuator_task_start(void);




