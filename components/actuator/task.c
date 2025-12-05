#include "actuator.h"
#include "app_pins.h"
#include "debug.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "ACT_TASK"

typedef struct {
    int pin;
    int stable;     // debounced (1=released, 0=pressed)
    int last;
    int cnt;
    uint32_t down_ms;
    bool long_active;
} btn_t;

static inline int debounce_sample(btn_t *b){
    int lvl = gpio_get_level(b->pin);
    if (lvl == b->stable){
        b->cnt = 0;
    } else {
        if (++b->cnt >= 2){ // 40 ms debounce
            b->stable = lvl;
            b->cnt = 0;
        }
    }
    return b->stable;
}

static void task_fn(void *arg){
    (void)arg;
    const int TICK_MS = 20;

    btn_t b1 = { .pin=APP_BTN1_GPIO, .stable=1, .last=1 };
    btn_t b2 = { .pin=APP_BTN2_GPIO, .stable=1, .last=1 };

    uint32_t ms=0;
    for(;;){
        int s1 = debounce_sample(&b1);
        int s2 = debounce_sample(&b2);

        bool b1_fall = (b1.last==1 && s1==0);
        bool b1_rise = (b1.last==0 && s1==1);
        (void)b1_rise;
        bool b2_fall = (b2.last==1 && s2==0);
        bool b2_rise = (b2.last==0 && s2==1);
        (void)b2_rise;

        b1.last=s1; b2.last=s2;

        bool auto_run = actuator_is_auto_running();

        if (!auto_run){
            // Short press on either button → start non-interruptible flip (extend→retract)
            if (b1_fall || b2_fall){
                actuator_flip_switch();
            }

#if APP_JOG_ENABLED
            // (Kept for future) Long-hold jogs
            if (b1_fall) b1.down_ms = ms;
            if (!b1.long_active && s1==0 && (ms - b1.down_ms) >= APP_BTN_LONG_MS){ b1.long_active=true; actuator_jog_fwd_start(); }
            if (b1_rise){ if (b1.long_active) actuator_stop(); b1.long_active=false; }

            if (b2_fall) b2.down_ms = ms;
            if (!b2.long_active && s2==0 && (ms - b2.down_ms) >= APP_BTN_LONG_MS){ b2.long_active=true; actuator_jog_rev_start(); }
            if (b2_rise){ if (b2.long_active) actuator_stop(); b2.long_active=false; }
#endif
        } else {
            // Ignore buttons while auto cycle is running (non-interruptible)
#if APP_ALLOW_ESTOP_DURING_AUTO
            if (s1==0 && s2==0){ actuator_estop(); }
#endif
        }

        actuator_tick_20ms();
        vTaskDelay(pdMS_TO_TICKS(TICK_MS));
        ms += TICK_MS;
    }
}

esp_err_t actuator_task_start(void){
    actuator_init();
    BaseType_t ok = xTaskCreatePinnedToCore(task_fn, "actuator_task", 4096, NULL, 8, NULL, tskNO_AFFINITY);
    return ok==pdPASS ? ESP_OK : ESP_FAIL;
}
//--- components/app_config ---

