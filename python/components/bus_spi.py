"""
SPI bus driver for MicroPython.
Simplified interface for SPI communication (MAX31855 thermocouple).
"""

from machine import SPI, Pin
import app_config as cfg

class SPIDevice:
    """SPI device wrapper with chip select."""
    
    def __init__(self, spi, cs_pin):
        self.spi = spi
        self.cs = Pin(cs_pin, Pin.OUT)
        self.cs.value(1)  # CS idle high
    
    def readinto(self, buf):
        """Read data into buffer with CS control."""
        self.cs.value(0)  # Select device
        self.spi.readinto(buf)
        self.cs.value(1)  # Deselect device

# Global SPI bus instance
_spi = None
_tc_device = None

def bus_spi_init():
    """Initialize SPI bus."""
    global _spi
    _spi = SPI(cfg.SPI_HOST,
               baudrate=1000000,  # 1 MHz for MAX31855
               polarity=0,
               phase=0,
               sck=Pin(cfg.SPI_SCLK),
               mosi=Pin(cfg.SPI_MOSI),
               miso=Pin(cfg.SPI_MISO))
    return True

def bus_spi_add_tc_device():
    """
    Add MAX31855 thermocouple device to SPI bus.
    
    Returns:
        SPIDevice instance for thermocouple
    """
    global _spi, _tc_device
    if not _spi:
        return None
    
    _tc_device = SPIDevice(_spi, cfg.TC_CS)
    return _tc_device

def get_spi():
    """Get the global SPI instance."""
    return _spi

def get_tc_device():
    """Get the thermocouple SPI device."""
    return _tc_device
