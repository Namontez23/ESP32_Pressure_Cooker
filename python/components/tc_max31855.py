"""
MAX31855 thermocouple driver for MicroPython.
Reads temperature from MAX31855 SPI thermocouple amplifier.
"""

import struct

class TCReading:
    """Container for MAX31855 reading data."""
    def __init__(self):
        self.raw = 0
        self.tc_celsius = float('nan')
        self.cj_celsius = 0.0
        self.fault = False
        self.oc = False     # Open circuit
        self.scg = False    # Short to GND
        self.scv = False    # Short to VCC


def tc_max31855_read(spi_device):
    """
    Read temperature from MAX31855.
    
    Args:
        spi_device: Configured SPI device (machine.SPI with CS pin configured)
    
    Returns:
        TCReading object with temperature and fault information
    """
    out = TCReading()
    
    if not spi_device:
        return out
    
    # Read 32 bits (4 bytes) from MAX31855
    rx_data = bytearray(4)
    spi_device.readinto(rx_data)
    
    # MAX31855 is MSB-first, convert to uint32
    raw = struct.unpack('>I', rx_data)[0]
    out.raw = raw
    
    # Fault summary + specific bits
    out.fault = (raw & 0x00010000) != 0
    out.scv = (raw & 0x00000004) != 0
    out.scg = (raw & 0x00000002) != 0
    out.oc = (raw & 0x00000001) != 0
    
    # Thermocouple temperature: bits [31:18], signed 14-bit, 0.25°C/LSB
    tc14 = (raw >> 18) & 0x3FFF
    if tc14 & 0x2000:  # Sign extend
        tc14 |= 0xC000
    # Convert to signed 16-bit then to temp
    if tc14 & 0x8000:
        tc14 = tc14 - 0x10000
    
    out.tc_celsius = float('nan') if out.fault else (tc14 * 0.25)
    
    # Cold-junction temperature: bits [15:4], signed 12-bit, 0.0625°C/LSB
    cj12 = (raw >> 4) & 0x0FFF
    if cj12 & 0x0800:  # Sign extend
        cj12 |= 0xF000
    # Convert to signed 16-bit then to temp
    if cj12 & 0x8000:
        cj12 = cj12 - 0x10000
    
    out.cj_celsius = cj12 * 0.0625
    
    return out
