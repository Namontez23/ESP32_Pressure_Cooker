"""
Sensors module for ESP32 Pressure Cooker.
Handles thermocouple (MAX31855) and pressure sensor (ADC) readings.
MicroPython version.
"""

from machine import ADC, Pin
import math
from tc_max31855 import tc_max31855_read
import app_config as cfg

class Sensors:
    """Sensor manager for temperature and pressure readings."""
    
    UNIT_METRIC = cfg.UNITS_METRIC  # kg/cm², °C
    UNIT_USCS = cfg.UNITS_USCS      # psi, °F
    
    def __init__(self):
        self._unit = cfg.DEFAULT_UNITS
        self._adc = None
        self._tc_spi = None
        self._initialized = False
        
    def init(self):
        """Initialize sensor hardware."""
        # Setup ADC for pressure sensor
        self._adc = ADC(Pin(cfg.PRESSURE_ADC_PIN))
        self._adc.atten(cfg.PRESSURE_ADC_ATTEN)
        self._adc.width(ADC.WIDTH_12BIT)  # 12-bit resolution (0-4095)
        
        self._initialized = True
        return True
    
    def attach_tc(self, spi_device):
        """
        Attach MAX31855 SPI device handle.
        
        Args:
            spi_device: Configured SPI device with CS pin
        """
        self._tc_spi = spi_device
        return self._tc_spi is not None
    
    def set_unit(self, unit):
        """Set unit system (UNIT_METRIC or UNIT_USCS)."""
        self._unit = unit
    
    def get_unit(self):
        """Get current unit system."""
        return self._unit
    
    def temp_unit_sym(self):
        """Get temperature unit symbol."""
        return "F" if self._unit == self.UNIT_USCS else "C"
    
    def press_unit_sym(self):
        """Get pressure unit symbol."""
        return "psi" if self._unit == self.UNIT_USCS else "ksc"  # or "kg/cm2"
    
    def _adc_read_volts(self):
        """Read ADC and convert to voltage with averaging."""
        if not self._adc:
            return 0.0
        
        # Average 8 readings
        N = 8
        total = sum(self._adc.read() for _ in range(N))
        raw = total // N
        
        # Convert to voltage (ADC is 12-bit, 0-3.3V with attenuation)
        # With ATTN_11DB, full scale is approximately 3.6V
        volts = (raw / 4095.0) * 3.3
        
        return volts
    
    def _map_voltage_to_kgcm2(self, v):
        """Map voltage to kg/cm² (metric-centered mapping)."""
        ratio = (v - cfg.PRESSURE_V_PIN_MIN) / (cfg.PRESSURE_V_PIN_MAX - cfg.PRESSURE_V_PIN_MIN)
        ratio = max(0.0, min(1.0, ratio))  # Clamp to [0, 1]
        return cfg.PRESSURE_P_MIN_KGCM2 + ratio * (cfg.PRESSURE_P_MAX_KGCM2 - cfg.PRESSURE_P_MIN_KGCM2)
    
    # ===== Metric-first pressure =====
    def read_pressure_kgcm2(self):
        """Read pressure in kg/cm²."""
        volts = self._adc_read_volts()
        return self._map_voltage_to_kgcm2(volts)
    
    def read_pressure_psi(self):
        """Read pressure in psi."""
        kgcm2 = self.read_pressure_kgcm2()
        return kgcm2 * cfg.KGCM2_TO_PSI
    
    def read_pressure_unit(self, unit):
        """Read pressure in specified unit."""
        if unit == self.UNIT_USCS:
            return self.read_pressure_psi()
        return self.read_pressure_kgcm2()
    
    def read_pressure_current(self):
        """Read pressure in currently selected unit."""
        return self.read_pressure_unit(self._unit)
    
    # ===== Metric-first temperature =====
    def read_tc_c(self):
        """Read thermocouple temperature in °C."""
        if not self._tc_spi:
            return float('nan')
        
        reading = tc_max31855_read(self._tc_spi)
        return reading.tc_celsius
    
    def read_tc_f(self):
        """Read thermocouple temperature in °F."""
        tc_c = self.read_tc_c()
        if math.isnan(tc_c):
            return float('nan')
        return cfg.c_to_f(tc_c)
    
    def read_tc_unit(self, unit):
        """Read temperature in specified unit."""
        if unit == self.UNIT_USCS:
            return self.read_tc_f()
        return self.read_tc_c()
    
    def read_tc_current(self):
        """Read temperature in currently selected unit."""
        return self.read_tc_unit(self._unit)
    
    def debug_read(self):
        """
        Debug helper: returns raw ADC, mV, and volts.
        
        Returns:
            tuple: (raw, mv, volts)
        """
        if not self._adc:
            return (0, 0, 0.0)
        
        raw = self._adc.read()
        volts = (raw / 4095.0) * 3.3
        mv = int(volts * 1000)
        
        return (raw, mv, volts)


# Global singleton instance
_sensors = Sensors()

def sensors_init():
    """Initialize sensors module."""
    return _sensors.init()

def sensors_attach_tc(spi_device):
    """Attach MAX31855 SPI device."""
    return _sensors.attach_tc(spi_device)

def sensors_set_unit(unit):
    """Set unit system."""
    _sensors.set_unit(unit)

def sensors_get_unit():
    """Get current unit system."""
    return _sensors.get_unit()

def sensors_temp_unit_sym():
    """Get temperature unit symbol."""
    return _sensors.temp_unit_sym()

def sensors_press_unit_sym():
    """Get pressure unit symbol."""
    return _sensors.press_unit_sym()

def sensors_read_tc_c():
    """Read thermocouple in °C."""
    return _sensors.read_tc_c()

def sensors_read_tc_f():
    """Read thermocouple in °F."""
    return _sensors.read_tc_f()

def sensors_read_tc_unit(unit):
    """Read thermocouple in specified unit."""
    return _sensors.read_tc_unit(unit)

def sensors_read_tc_current():
    """Read thermocouple in current unit."""
    return _sensors.read_tc_current()

def sensors_read_pressure_kgcm2():
    """Read pressure in kg/cm²."""
    return _sensors.read_pressure_kgcm2()

def sensors_read_pressure_psi():
    """Read pressure in psi."""
    return _sensors.read_pressure_psi()

def sensors_read_pressure_unit(unit):
    """Read pressure in specified unit."""
    return _sensors.read_pressure_unit(unit)

def sensors_read_pressure_current():
    """Read pressure in current unit."""
    return _sensors.read_pressure_current()

def sensors_debug_read():
    """Debug helper for raw ADC readings."""
    return _sensors.debug_read()
