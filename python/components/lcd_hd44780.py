"""
LCD HD44780 driver for MicroPython (I2C backpack via PCF8574).
Supports 16x2 character LCD displays.
"""

import time
from machine import I2C, Pin
import app_config as cfg

# PCF8574 bit map (common variant):
# P0=RS, P1=RW(0), P2=EN, P3=BL, P4=D4, P5=D5, P6=D6, P7=D7
RS = 1 << 0
EN = 1 << 2
BL = 1 << 3

class LCD:
    """HD44780 LCD driver over I2C backpack."""
    
    def __init__(self, i2c, addr=cfg.LCD_I2C_ADDR):
        self.i2c = i2c
        self.addr = addr
        self.backlight = True
        self.ready = False
        
    def _write_pcf(self, data):
        """Write byte to PCF8574."""
        if self.backlight:
            data |= BL
        try:
            self.i2c.writeto(self.addr, bytes([data]))
            return True
        except Exception as e:
            print(f"LCD write error: {e}")
            return False
    
    def _strobe(self, data):
        """Strobe enable line."""
        if not self._write_pcf(data | EN):
            return False
        time.sleep_us(500)
        return self._write_pcf(data & ~EN)
    
    def _write4(self, nibble, rs):
        """Write 4-bit nibble."""
        data = (nibble & 0xF0) | (RS if rs else 0)
        if not self._write_pcf(data):
            return False
        return self._strobe(data)
    
    def _cmd(self, c):
        """Send command to LCD."""
        if not self._write4(c & 0xF0, 0):
            return False
        if not self._write4((c << 4) & 0xF0, 0):
            return False
        time.sleep_ms(2)
        return True
    
    def _data(self, d):
        """Send data to LCD."""
        if not self._write4(d & 0xF0, 1):
            return False
        if not self._write4((d << 4) & 0xF0, 1):
            return False
        return True
    
    def init(self):
        """Initialize LCD display."""
        self.ready = False
        
        # 4-bit init sequence (per HD44780 spec for I2C expanders)
        time.sleep_ms(50)  # Power-on wait
        
        if not self._write4(0x30, 0):
            return False
        time.sleep_ms(5)
        
        if not self._write4(0x30, 0):
            return False
        time.sleep_us(200)
        
        if not self._write4(0x30, 0):
            return False
        time.sleep_us(200)
        
        if not self._write4(0x20, 0):  # Set 4-bit
            return False
        
        if not self._cmd(0x28):  # Function set: 4-bit, 2 lines, 5x8
            return False
        if not self._cmd(0x08):  # Display off
            return False
        if not self._cmd(0x01):  # Clear
            return False
        time.sleep_ms(2)
        
        if not self._cmd(0x06):  # Entry mode: increment
            return False
        if not self._cmd(0x0C):  # Display on, cursor off
            return False
        
        self.ready = True
        return True
    
    def clear(self):
        """Clear display."""
        if not self.ready:
            return
        if self._cmd(0x01):
            time.sleep_ms(2)
    
    def set_cursor(self, row, col):
        """Set cursor position (row: 0-1, col: 0-15)."""
        if not self.ready:
            return
        # Row 0: 0x00-0x0F, Row 1: 0x40-0x4F
        addr = col + (0x40 if row else 0x00)
        self._cmd(0x80 | addr)
    
    def print(self, text):
        """Print text at current cursor position."""
        if not self.ready:
            return
        for char in text:
            self._data(ord(char))
    
    def printf(self, fmt, *args):
        """Print formatted text."""
        if not self.ready:
            return
        text = fmt % args
        self.print(text)
    
    def set_backlight(self, on):
        """Control backlight."""
        self.backlight = on
        self._write_pcf(0)


# Global LCD instance
_lcd = None

def lcd_init():
    """Initialize LCD module."""
    global _lcd
    i2c = I2C(cfg.I2C_PORT, scl=Pin(cfg.I2C_SCL), sda=Pin(cfg.I2C_SDA), freq=cfg.I2C_FREQ_HZ)
    _lcd = LCD(i2c)
    return _lcd.init()

def lcd_clear():
    """Clear LCD display."""
    if _lcd:
        _lcd.clear()

def lcd_set_cursor(row, col):
    """Set LCD cursor position."""
    if _lcd:
        _lcd.set_cursor(row, col)

def lcd_print(text):
    """Print text to LCD."""
    if _lcd:
        _lcd.print(text)

def lcd_printf(fmt, *args):
    """Print formatted text to LCD."""
    if _lcd:
        _lcd.printf(fmt, *args)

def lcd_set_backlight(on):
    """Set LCD backlight."""
    if _lcd:
        _lcd.set_backlight(on)
