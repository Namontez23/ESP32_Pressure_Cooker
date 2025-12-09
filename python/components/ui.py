"""
UI module for ESP32 Pressure Cooker.
Manages LCD display and user interface.
MicroPython version.
"""

from lcd_hd44780 import lcd_clear, lcd_set_cursor, lcd_print, lcd_printf
from sensors import sensors_get_unit, sensors_read_tc_unit, sensors_read_pressure_unit
from sensors import sensors_temp_unit_sym, sensors_press_unit_sym
from sensors import Sensors

def ui_init():
    """Initialize UI module."""
    # Assume lcd_init() was already called successfully in init sequence
    # Just clear the display and show a tiny boot marker
    lcd_clear()
    lcd_set_cursor(0, 0)
    lcd_print("UI ready...")
    return True

def ui_draw_status(ssr_on, fwd, rev):
    """
    Minimal entry: pull current-unit values from sensors facade.
    
    Args:
        ssr_on: SSR (heater) state
        fwd: Motor forward state
        rev: Motor reverse state
    """
    u = sensors_get_unit()
    t = sensors_read_tc_unit(u)
    p = sensors_read_pressure_unit(u)
    t_sym = sensors_temp_unit_sym()   # "C" or "F"
    p_sym = sensors_press_unit_sym()  # "kg/cm2"/"ksc" or "psi"
    
    lcd_clear()
    lcd_set_cursor(0, 0)
    lcd_printf("T:%6.2f%s", t, t_sym)
    
    # USCS: include leading space before P:, show 2 decimals
    if u == Sensors.UNIT_USCS:
        lcd_printf(" P:%5.2f%s", p, p_sym)   # e.g., " P:30.00psi"
    else:
        # Metric: keep leading space, 2 decimals, no width padding before digits
        lcd_printf(" P:%0.2f%s", p, p_sym)   # e.g., " P:2.10kg/cm2" or "ksc"
    
    lcd_set_cursor(1, 0)
    lcd_printf("SSR:%s M:%s%s",
               "ON " if ssr_on else "OFF",
               "R" if fwd else "",
               "F" if rev else "")

def ui_show_status_units(temp_val, pressure_val, unit, ssr_on, fwd, rev):
    """
    Explicit unitful variant (kept for direct calls if you want them).
    
    Args:
        temp_val: Temperature value
        pressure_val: Pressure value
        unit: Unit system (UNIT_METRIC or UNIT_USCS)
        ssr_on: SSR state
        fwd: Motor forward state
        rev: Motor reverse state
    """
    t_sym = "F" if unit == Sensors.UNIT_USCS else "C"
    p_sym = "psi" if unit == Sensors.UNIT_USCS else "ksc"  # or "kg/cm2"
    
    lcd_clear()
    lcd_set_cursor(0, 0)
    lcd_printf("T:%6.2f%s", temp_val, t_sym)
    
    if unit == Sensors.UNIT_USCS:
        lcd_printf(" P:%5.2f%s", pressure_val, p_sym)  # Leading space before P:
    else:
        lcd_printf(" P:%0.2f%s", pressure_val, p_sym)
    
    lcd_set_cursor(1, 0)
    lcd_printf("SSR:%s M:%s%s",
               "ON " if ssr_on else "OFF",
               "R" if fwd else "",
               "F" if rev else "")

def ui_draw_status_runtime():
    """Simple LCD smoke test: no sensors, no brain, no actuator."""
    global _counter
    
    # Simple LCD smoke test
    lcd_clear()
    
    # Line 0: counter
    lcd_set_cursor(0, 0)
    lcd_printf("LCD TEST %04u", _counter)
    
    # Line 1: fixed known string (exactly 16 chars for a 16x2)
    lcd_set_cursor(1, 0)
    lcd_print("0123456789ABCDEF")
    
    _counter += 1

# Counter for runtime test
_counter = 0
