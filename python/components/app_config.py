"""
Application configuration and pin definitions for ESP32 Pressure Cooker.
MicroPython version.
"""

from machine import Pin, ADC

# ====================== I2C (LCD backpack) ======================
I2C_PORT = 0
I2C_SDA = 21
I2C_SCL = 22
I2C_FREQ_HZ = 400000
LCD_I2C_ADDR = 0x27  # Common; some boards use 0x3F

# ====================== Units policy (global default) ======================
UNITS_METRIC = 0  # kg/cm², °C
UNITS_USCS = 1    # psi, °F

# Set to 1 for USCS (imperial), 0 for metric
UNITS_SELECTOR = 1
DEFAULT_UNITS = UNITS_USCS if UNITS_SELECTOR == 1 else UNITS_METRIC

# ====================== SPI (MAX31855) ==========================
SPI_HOST = 2  # SPI2_HOST (HSPI)
SPI_SCLK = 18
SPI_MISO = 19
SPI_MOSI = 23
TC_CS = 27  # Thermocouple chip select

# ====================== Pressure Sensor (ADC1) ==================
# Electrical calibration: pin-level voltage span after 2/3 divider
PRESSURE_ADC_PIN = 32  # GPIO32 (ADC1_CH4)
PRESSURE_ADC_ATTEN = ADC.ATTN_11DB  # Up to ~3.6V

PRESSURE_V_PIN_MIN = 0.334  # V at 0 kg/cm²
PRESSURE_V_PIN_MAX = 2.997  # V at full-scale

# ---- Units & conversions (metric-centered) ----
KGCM2_TO_PSI = 14.223343
PSI_TO_KGCM2 = 1.0 / KGCM2_TO_PSI

# Metric-centered mechanical calibration
PRESSURE_P_MIN_KGCM2 = 0.0
PRESSURE_P_MAX_KGCM2 = 2.10  # (~30 psi)

# ====================== Safety limits for control logic =====================
MAX_PRESSURE_KGCM2 = 1.41  # ~20 psi safety ceiling
MAX_TEMP_C = 125.0  # Hard ceiling (~20 psi boiling water)

PRESSURE_P_MIN_PSI = PRESSURE_P_MIN_KGCM2 * KGCM2_TO_PSI
PRESSURE_P_MAX_PSI = PRESSURE_P_MAX_KGCM2 * KGCM2_TO_PSI

# ---- Temperature conversions (metric-first) ----
def c_to_f(c):
    return c * 9.0 / 5.0 + 32.0

def f_to_c(f):
    return (f - 32.0) * 5.0 / 9.0

# ====================== Outputs ================================
SSR_GPIO = 13
MOTOR_FWD_GPIO = 25  # FWD line (retract)
MOTOR_REV_GPIO = 26  # REV line (extend)
ALARM_GPIO = 17

# Output polarity (True = active-high module, False = active-low module)
SSR_ACTIVE_HIGH = True
ALARM_ACTIVE_HIGH = True

# ====================== Buttons ================================
BTN1_GPIO = 14  # to GND; pull-up enabled
BTN2_GPIO = 33

# Button/actuation behavior feature flags
JOG_ENABLED = False
BTN_LONG_MS = 800  # Long-press threshold for jog
ALLOW_ESTOP_DURING_AUTO = True  # Both buttons held -> E-STOP during AUTO

# ====================== Actuator Timing (ms) ====================
ACTUATOR_DEADTIME_MS = 200    # Direction-change blanking
ACTUATOR_MAXRUN_MS = 22000    # Hard cap for any leg
ACT_EXTEND_MS = 10000         # AUTO phase 1
ACT_RETRACT_MS = 10000        # AUTO phase 2

# ====================== Debug flags =============================
DEBUG_I2C = False
DEBUG_SENSORS = False
DEBUG_CONTROL = False
DEBUG_BRAIN = False

# Compile-time feature flags
HEAT_ENABLE = False  # Set to True to enable heater control
