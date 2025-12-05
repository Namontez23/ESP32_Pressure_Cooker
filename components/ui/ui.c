#include "ui.h"
#include "lcd_hd44780.h"
#include "debug.h"
#include "sensors.h"
#include "brain.h"      // <-- ADD
#include "actuator.h"   // <-- ADD'

esp_err_t ui_init(void) {
    // Assume lcd_init() was already called successfully in init_sequence_run().
    // Just clear the display and show a tiny boot marker.
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print("UI ready...");
    return ESP_OK;
}

/* Minimal entry: pull current-unit values from sensors facade */
void ui_draw_status(bool ssr_on, bool fwd, bool rev) {
    const int   u    = sensors_get_unit();
    const float t    = sensors_read_tc_unit(u);
    const float p    = sensors_read_pressure_unit(u);
    const char *tSym = sensors_temp_unit_sym();   // "C" or "F"
    const char *pSym = sensors_press_unit_sym();  // "kg/cm2"/"ksc" or "psi"

    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_printf("T:%6.2f%s", t, tSym);

    // USCS: include leading space before P:, show 2 decimals
    if (u == SENS_UNIT_USCS) {
        lcd_printf(" P:%5.2f%s", p, pSym);   // e.g., " P:30.00psi"
    } else {
        // Metric: keep leading space, 2 decimals, no width padding before digits
        lcd_printf(" P:%0.2f%s", p, pSym);   // e.g., " P:2.10kg/cm2" or "ksc"
    }

    lcd_set_cursor(1, 0);
    lcd_printf("SSR:%s M:%s%s",
        ssr_on ? "ON " : "OFF",
        fwd ? "R" : "", rev ? "F" : "");
}

/* Explicit unitful variant (kept for direct calls if you want them) */
void ui_show_status_units(float temp_val, float pressure_val, int unit,
                          bool ssr_on, bool fwd, bool rev) {
    const char *tSym = (unit == SENS_UNIT_USCS) ? "F"   : "C";
    const char *pSym = (unit == SENS_UNIT_USCS) ? "psi" : "ksc";  // or "kg/cm2"

    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_printf("T:%6.2f%s", temp_val, tSym);

    if (unit == SENS_UNIT_USCS) {
        lcd_printf(" P:%5.2f%s", pressure_val, pSym);  // leading space before P:
    } else {
        lcd_printf(" P:%0.2f%s", pressure_val, pSym);
    }

    lcd_set_cursor(1, 0);
    lcd_printf("SSR:%s M:%s%s",
        ssr_on ? "ON " : "OFF",
        fwd ? "R" : "", rev ? "F" : "");
}

void ui_draw_status_runtime(void)
{
    static uint32_t ctr = 0;

    // Simple LCD smoke test: no sensors, no brain, no actuator
    lcd_clear();

    // Line 0: counter
    lcd_set_cursor(0, 0);
    lcd_printf("LCD TEST %04u", (unsigned)ctr);

    // Line 1: fixed known string (exactly 16 chars for a 16x2)
    lcd_set_cursor(1, 0);
    lcd_print("0123456789ABCDEF");

    ctr++;
}

