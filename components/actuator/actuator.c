#include "actuator.h"
#include "control.h"
#include "app_pins.h"
#include "debug.h"
#ifndef APP_ACTUATOR_DEADTIME_MS
#define APP_ACTUATOR_DEADTIME_MS 0
#endif
#ifndef APP_ACTUATOR_MAXRUN_MS
#define APP_ACTUATOR_MAXRUN_MS 0
#endif
#ifndef APP_ACT_EXTEND_MS
#define APP_ACT_EXTEND_MS 0
#endif
#ifndef APP_ACT_RETRACT_MS
#define APP_ACT_RETRACT_MS 0
#endif
#define TAG "ACT"

static act_state_t s_state = ACT_IDLE;
static bool s_fwd=false, s_rev=false;
static uint32_t s_elapsed_ms=0;
static uint32_t s_last_dt_ms=0;
static uint32_t s_dead_ms=0;

// flip-switch state
static uint32_t s_phase_remaining_ms=0;  // time left in current AUTO phase

static inline void drive(bool fwd, bool rev){
    // mutual exclusion + hardware updates
    if (fwd && rev){ fwd=false; rev=false; }
    control_motor_reverse(false);
    control_motor_forward(false);
    if (fwd) control_motor_forward(true);
    if (rev) control_motor_reverse(true);
    s_fwd=fwd; s_rev=rev;
}

esp_err_t actuator_init(void){
    s_state=ACT_IDLE;
    s_fwd=s_rev=false;
    s_elapsed_ms=0; s_last_dt_ms=0; s_dead_ms=0;
    s_phase_remaining_ms=0;
    drive(false,false);
    return ESP_OK;
}

void actuator_estop(void){
    drive(false,false);
    s_state=ACT_IDLE;
    s_elapsed_ms=0;
    s_phase_remaining_ms=0;
}

void actuator_stop(void){
    if (s_state==ACT_MOVING_FWD || s_state==ACT_MOVING_REV ||
        s_state==ACT_AUTO_EXTEND || s_state==ACT_AUTO_RETRACT)
    {
        s_last_dt_ms = s_elapsed_ms;
    }
    drive(false,false);
    s_state=ACT_IDLE;
    s_elapsed_ms=0;
    s_phase_remaining_ms=0;
}

static void start_dir(bool fwd){
    // direction change → deadtime
    if ((fwd && s_rev) || (!fwd && s_fwd)){
        drive(false,false);
        s_state=ACT_DEADTIME;
        s_dead_ms = APP_ACTUATOR_DEADTIME_MS;
        return;
    }
    drive(fwd, !fwd);
    s_elapsed_ms=0;
    s_state = fwd ? ACT_MOVING_FWD : ACT_MOVING_REV;
}

void actuator_jog_fwd_start(void){ start_dir(true); }   // retract (GPIO25)
void actuator_jog_rev_start(void){ start_dir(false); }  // extend  (GPIO26)

void actuator_flip_switch(void){
    // Begin AUTO: phase 1 = EXTEND (REV pin, GPIO26) for APP_ACT_EXTEND_MS
    // default position is fully retracted, so first go extend.
    // Ensure motor is idle before starting
    actuator_stop();
    drive(false,false);
    s_state = ACT_AUTO_EXTEND;
    s_elapsed_ms = 0;
    s_phase_remaining_ms = APP_ACT_EXTEND_MS;
    // kick direction now
    drive(false,true); // REV=extend
}

void actuator_tick_20ms(void){
    switch (s_state){
        case ACT_IDLE:
            break;

        case ACT_DEADTIME:
            if (s_dead_ms > 20) {
                s_dead_ms -= 20;
            } else {
                s_dead_ms = 0;
                if (s_phase_remaining_ms > 0) {
                    // Start retract phase now
                    drive(true, false);      // FWD = retract
                    s_state = ACT_AUTO_RETRACT;
                    s_elapsed_ms = 0;
                } else {
                    s_state = ACT_IDLE;
                }
            }
            break;

        // ⬇️ RE-ADD THESE TWO CASES
        case ACT_MOVING_FWD:   // retract
        case ACT_MOVING_REV:   // extend
            s_elapsed_ms += 20;
            if (s_elapsed_ms >= APP_ACTUATOR_MAXRUN_MS){
                DBG_LOG(DBG_CONTROL, TAG, "Watchdog stop after %u ms", (unsigned)s_elapsed_ms);
                actuator_stop();
            }
            break;
        // ⬆️

        case ACT_AUTO_EXTEND:
            s_elapsed_ms += 20;
            if (s_elapsed_ms >= APP_ACTUATOR_MAXRUN_MS){
                DBG_LOG(DBG_CONTROL, TAG, "AUTO extend watchdog stop @%u ms", (unsigned)s_elapsed_ms);
                actuator_stop();
                break;
            }
            if (s_elapsed_ms >= s_phase_remaining_ms){
                // finished extend → deadtime → prep retract
                drive(false,false);
                s_state = ACT_DEADTIME;
                s_dead_ms = APP_ACTUATOR_DEADTIME_MS;
                s_phase_remaining_ms = APP_ACT_RETRACT_MS;
                s_elapsed_ms = 0;
            }
            break;

        case ACT_AUTO_RETRACT:
            s_elapsed_ms += 20;
            if (s_elapsed_ms >= APP_ACTUATOR_MAXRUN_MS){
                DBG_LOG(DBG_CONTROL, TAG, "AUTO retract watchdog stop @%u ms", (unsigned)s_elapsed_ms);
                actuator_stop();
                break;
            }
            if (s_elapsed_ms >= s_phase_remaining_ms){
                actuator_stop();
            }
            break;

        default:
            break;
    }
}

void actuator_get_status(act_status_t *out){
    if (!out) return;
    out->state = s_state;
    out->fwd_on = s_fwd;
    out->rev_on = s_rev;
    out->run_ms = s_elapsed_ms;
    out->last_dt_ms = s_last_dt_ms;
}

bool actuator_is_auto_running(void){
    // Auto cycle is two phases: extend then retract
    return (s_state == ACT_AUTO_EXTEND) || (s_state == ACT_AUTO_RETRACT);
}

bool actuator_is_busy(void){
    // Consider any non-idle state as busy (including deadtime and auto)
    return (s_state != ACT_IDLE);
}




