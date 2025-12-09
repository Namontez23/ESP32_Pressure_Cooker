"""
Main entry point for ESP32 Pressure Cooker (MicroPython version).

To run:
1. Upload all files in python/components/ to the ESP32
2. Upload this main.py to the ESP32 as main.py or boot.py
3. The script will run on boot

For bare LCD test mode, set LCD_BARE_TEST = True
For full system operation, set LCD_BARE_TEST = False
"""

import time
import sys

# Add components to path
sys.path.append('/components')

import app_config as cfg
from init_seq import init_sequence_run
from ui import ui_init, ui_draw_status_runtime
from brain import brain_task_start
from actuator import actuator_task_start
from machine import Pin

# Set this to True to run bare LCD test, False to run normal init_seq path
LCD_BARE_TEST = True

def bare_lcd_test():
    """Run bare LCD test without full initialization."""
    print("=== BARE LCD TEST MODE (no init_seq, no sensors, no tasks) ===")
    
    # --- I2C init (direct) ---
    print(f"Init I2C port={cfg.I2C_PORT} SDA={cfg.I2C_SDA} SCL={cfg.I2C_SCL} freq={cfg.I2C_FREQ_HZ}")
    
    from bus_i2c import bus_i2c_init
    if not bus_i2c_init():
        print("ERROR: bus_i2c_init() failed")
        return
    
    print(f"Init LCD at I2C addr 0x{cfg.LCD_I2C_ADDR:02X}...")
    from lcd_hd44780 import lcd_init, lcd_set_backlight, lcd_clear, lcd_set_cursor, lcd_print, lcd_printf
    
    if not lcd_init():
        print("ERROR: LCD init failed in bare test; aborting loop.")
        while True:
            time.sleep(1)
        return
    
    lcd_set_backlight(True)
    lcd_clear()
    lcd_set_cursor(0, 0)
    lcd_print("LCD BARE TEST")
    lcd_set_cursor(1, 0)
    lcd_print("0123456789ABCDEF")
    
    ctr = 0
    print("Entering bare LCD loop...")
    
    while True:
        lcd_clear()
        lcd_set_cursor(0, 0)
        lcd_printf("LCD TEST %04u", ctr)
        lcd_set_cursor(1, 0)
        lcd_print("0123456789ABCDEF")
        ctr += 1
        time.sleep_ms(500)

def main_normal():
    """Run normal operation with full initialization."""
    print("Running init_sequence_run()...")
    if not init_sequence_run():
        print("ERROR: init_sequence_run() failed")
        return
    print("init_sequence_run() complete")
    
    # ===== UI: assume LCD is already initialised by init_seq =====
    print("Init UI wrapper...")
    if not ui_init():
        print("ERROR: ui_init() failed")
        return
    
    # ===== Start background control tasks =====
    print("Starting brain + actuator tasks...")
    if not brain_task_start():
        print("ERROR: brain_task_start() failed")
        return
    
    if not actuator_task_start():
        print("ERROR: actuator_task_start() failed")
        return
    
    print("Entering main UI loop...")
    
    # Setup button pins for debugging
    btn1 = Pin(cfg.BTN1_GPIO, Pin.IN, Pin.PULL_UP)
    btn2 = Pin(cfg.BTN2_GPIO, Pin.IN, Pin.PULL_UP)
    
    while True:
        ui_draw_status_runtime()
        
        if cfg.DEBUG_CONTROL:  # Using DEBUG_CONTROL as proxy for button debug
            b1 = btn1.value()
            b2 = btn2.value()
            print(f"BTN: BTN1:{b1} BTN2:{b2}")
        
        time.sleep_ms(500)

def main():
    """Main entry point."""
    print("ESP32 Pressure Cooker - MicroPython Version")
    print(f"Debug mask: I2C={cfg.DEBUG_I2C} SENSORS={cfg.DEBUG_SENSORS} CONTROL={cfg.DEBUG_CONTROL}")
    
    try:
        if LCD_BARE_TEST:
            bare_lcd_test()
        else:
            main_normal()
    except KeyboardInterrupt:
        print("\nShutdown by user")
    except Exception as e:
        print(f"ERROR: Unhandled exception: {e}")
        import sys
        sys.print_exception(e)

# Run main if this is the entry point
if __name__ == '__main__':
    main()
