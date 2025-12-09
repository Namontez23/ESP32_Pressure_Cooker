"""
Initialization sequence for ESP32 Pressure Cooker.
Sets up all hardware and performs sanity checks.
MicroPython version.
"""

import math
from bus_i2c import bus_i2c_init
from bus_spi import bus_spi_init, bus_spi_add_tc_device
from lcd_hd44780 import lcd_init, lcd_clear, lcd_set_cursor, lcd_print, lcd_set_backlight
from sensors import sensors_init, sensors_attach_tc, sensors_read_tc_c, sensors_debug_read
from control import control_init, control_set_ssr, control_set_alarm
from control import control_motor_forward, control_motor_reverse
from machine import Pin
import app_config as cfg

def i2c_scan():
    """Scan I2C bus for devices."""
    from bus_i2c import get_i2c
    i2c = get_i2c()
    if not i2c:
        print("I2C not initialized")
        return
    
    print(f"I2C scan on port {cfg.I2C_PORT}:")
    devices = i2c.scan()
    
    if devices:
        for addr in devices:
            print(f" - Found device at 0x{addr:02X}")
    else:
        print(" - No devices found")

def init_sequence_run():
    """
    Run full initialization sequence.
    
    Returns:
        True on success, False on error
    """
    
    # ===== I2C + LCD =====
    print("Init I2C bus...")
    if not bus_i2c_init():
        print("ERROR: bus_i2c_init() failed")
        return False
    
    if cfg.DEBUG_I2C:
        i2c_scan()
    
    print(f"Init LCD at I2C addr 0x{cfg.LCD_I2C_ADDR:02X}...")
    if lcd_init():
        lcd_set_backlight(True)
        lcd_clear()
        lcd_set_cursor(0, 0)
        lcd_print("LCD OK")
        lcd_set_cursor(1, 0)
        lcd_print("Init sequence...")
    else:
        print("WARNING: LCD init failed (address/mapping/contrast?)")
    
    # ===== SPI + thermocouple wiring =====
    print("Init SPI bus...")
    if not bus_spi_init():
        print("ERROR: bus_spi_init() failed")
        return False
    
    print(f"Add thermocouple device on CS={cfg.TC_CS}...")
    tc_dev = bus_spi_add_tc_device()
    if not tc_dev:
        print("ERROR: bus_spi_add_tc_device() failed")
        return False
    
    print("Init sensors and attach thermocouple...")
    if not sensors_init():
        print("ERROR: sensors_init() failed")
        return False
    
    sensors_attach_tc(tc_dev)
    
    # ===== Control outputs (safe defaults) =====
    print("Init control outputs...")
    if not control_init():
        print("ERROR: control_init() failed")
        return False
    
    control_set_ssr(False)
    control_set_alarm(False)
    control_motor_forward(False)
    control_motor_reverse(False)
    
    # ===== Buttons =====
    print("Configure button inputs...")
    btn1 = Pin(cfg.BTN1_GPIO, Pin.IN, Pin.PULL_UP)
    btn2 = Pin(cfg.BTN2_GPIO, Pin.IN, Pin.PULL_UP)
    
    # ===== Sanity reads =====
    if cfg.DEBUG_SENSORS:
        adc_raw, adc_mv, adc_v = sensors_debug_read()
        print(f"SENS: ADC raw:{adc_raw:4d} mv:{adc_mv:4d} v:{adc_v:0.3f}")
    
    t_c = sensors_read_tc_c()
    if not math.isnan(t_c):
        print(f"SENS: TC sanity: {t_c:0.2f} C")
    else:
        print("SENS: TC sanity: NAN (fault or no probe?)")
    
    print("Init sequence complete")
    return True
