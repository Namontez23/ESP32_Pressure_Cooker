#include "control.h"
#include "app_pins.h"
#include "driver/gpio.h"
#include "debug.h"

static bool s_ssr=false, s_alarm=false;
static bool s_fwd=false, s_rev=false;

static inline void set_out_active(gpio_num_t pin, bool on, bool active_high) {
    // Physical level that represents requested "on"
    int level = on ? (active_high ? 1 : 0) : (active_high ? 0 : 1);
    gpio_set_level(pin, level);
}

esp_err_t control_init(void) {
    // Configure all outputs first
    gpio_config_t io = {
        .pin_bit_mask =
            (1ULL<<APP_SSR_GPIO) |
            (1ULL<<APP_MOTOR_FWD_GPIO) |
            (1ULL<<APP_MOTOR_REV_GPIO) |
            (1ULL<<APP_ALARM_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = 0, .pull_down_en = 0, .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t err = gpio_config(&io);
    if (err != ESP_OK) return err;

    // Force all to a known-safe idle state (OFF)
    s_ssr=false; s_alarm=false; s_fwd=false; s_rev=false;
    set_out_active(APP_SSR_GPIO,   s_ssr,   APP_SSR_ACTIVE_HIGH);
    set_out_active(APP_ALARM_GPIO, s_alarm, APP_ALARM_ACTIVE_HIGH);
    gpio_set_level(APP_MOTOR_FWD_GPIO, 0);
    gpio_set_level(APP_MOTOR_REV_GPIO, 0);
    return ESP_OK;
}

void control_set_ssr(bool on) {
    s_ssr = on;
    set_out_active(APP_SSR_GPIO, s_ssr, APP_SSR_ACTIVE_HIGH);
    DBG_LOG(DBG_CONTROL, "CTRL", "SSR=%d", on);
}
void control_set_alarm(bool on) {
    s_alarm = on;
    set_out_active(APP_ALARM_GPIO, s_alarm, APP_ALARM_ACTIVE_HIGH);
    DBG_LOG(DBG_CONTROL, "CTRL", "ALARM=%d", on);
}
void control_motor_forward(bool on) {
    if (on) { s_rev=false; gpio_set_level(APP_MOTOR_REV_GPIO, 0); }
    s_fwd = on;
    gpio_set_level(APP_MOTOR_FWD_GPIO, on?1:0);
    DBG_LOG(DBG_CONTROL, "CTRL", "MOTOR FWD=%d REV=%d", on, 0);
}
void control_motor_reverse(bool on) {
    if (on) { s_fwd=false; gpio_set_level(APP_MOTOR_FWD_GPIO, 0); }
    s_rev = on;
    gpio_set_level(APP_MOTOR_REV_GPIO, on?1:0);
    DBG_LOG(DBG_CONTROL, "CTRL", "MOTOR FWD=%d REV=%d", 0, on);
}

bool control_get_ssr(void)   { return s_ssr; }
bool control_get_alarm(void) { return s_alarm; }




