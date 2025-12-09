"""
I2C bus driver for MicroPython.
Simplified interface for I2C communication.
"""

from machine import I2C, Pin
import app_config as cfg

# Global I2C bus instance
_i2c = None

def bus_i2c_init():
    """Initialize I2C bus."""
    global _i2c
    _i2c = I2C(cfg.I2C_PORT, 
               scl=Pin(cfg.I2C_SCL), 
               sda=Pin(cfg.I2C_SDA), 
               freq=cfg.I2C_FREQ_HZ)
    return True

def bus_i2c_write_byte(port, addr, data, timeout_ms=20):
    """
    Write a single byte to I2C device.
    
    Args:
        port: I2C port (ignored in MicroPython, uses global instance)
        addr: I2C device address
        data: Byte to write
        timeout_ms: Timeout in milliseconds (not used in MicroPython)
    
    Returns:
        True on success, False on error
    """
    global _i2c
    if not _i2c:
        return False
    
    try:
        _i2c.writeto(addr, bytes([data]))
        return True
    except Exception:
        return False

def bus_i2c_read(port, addr, nbytes, timeout_ms=20):
    """
    Read bytes from I2C device.
    
    Args:
        port: I2C port (ignored in MicroPython)
        addr: I2C device address
        nbytes: Number of bytes to read
        timeout_ms: Timeout in milliseconds (not used)
    
    Returns:
        Bytes read, or None on error
    """
    global _i2c
    if not _i2c:
        return None
    
    try:
        return _i2c.readfrom(addr, nbytes)
    except Exception:
        return None

def bus_i2c_scan(port):
    """
    Scan I2C bus for devices.
    
    Args:
        port: I2C port (ignored in MicroPython)
    
    Returns:
        List of device addresses found
    """
    global _i2c
    if not _i2c:
        return []
    
    try:
        return _i2c.scan()
    except Exception:
        return []

def get_i2c():
    """Get the global I2C instance."""
    return _i2c
