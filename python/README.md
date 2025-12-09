# ESP32 Pressure Cooker - MicroPython Port

This directory contains the MicroPython port of the ESP32 Pressure Cooker firmware.

## Directory Structure

```
python/
├── components/          # MicroPython modules (equivalent to C components)
│   ├── actuator.py     # Motor control with state machine
│   ├── app_config.py   # Configuration and pin definitions
│   ├── brain.py        # Control logic and safety policy
│   ├── bus_i2c.py      # I2C bus driver
│   ├── bus_spi.py      # SPI bus driver
│   ├── control.py      # Hardware control (SSR, motor, alarm)
│   ├── init_seq.py     # Initialization sequence
│   ├── lcd_hd44780.py  # LCD display driver (I2C backpack)
│   ├── sensors.py      # Sensor readings (temp, pressure)
│   ├── tc_max31855.py  # MAX31855 thermocouple driver
│   └── ui.py           # User interface
├── main.py             # Main entry point
└── README.md           # This file
```

## Installation

### Prerequisites
- ESP32 with MicroPython firmware installed
- USB connection to ESP32
- Tool for uploading files (ampy, mpremote, Thonny, etc.)

### Upload Files

1. **Using ampy:**
   ```powershell
   # Upload all component files
   ampy --port COM3 put components/app_config.py /components/app_config.py
   ampy --port COM3 put components/actuator.py /components/actuator.py
   ampy --port COM3 put components/brain.py /components/brain.py
   ampy --port COM3 put components/bus_i2c.py /components/bus_i2c.py
   ampy --port COM3 put components/bus_spi.py /components/bus_spi.py
   ampy --port COM3 put components/control.py /components/control.py
   ampy --port COM3 put components/init_seq.py /components/init_seq.py
   ampy --port COM3 put components/lcd_hd44780.py /components/lcd_hd44780.py
   ampy --port COM3 put components/sensors.py /components/sensors.py
   ampy --port COM3 put components/tc_max31855.py /components/tc_max31855.py
   ampy --port COM3 put components/ui.py /components/ui.py
   
   # Upload main file
   ampy --port COM3 put main.py
   ```

2. **Using mpremote:**
   ```powershell
   mpremote connect COM3 mkdir /components
   mpremote connect COM3 cp components/*.py :/components/
   mpremote connect COM3 cp main.py :
   ```

3. **Using Thonny:**
   - Open Thonny IDE
   - Connect to ESP32
   - Create `/components` folder on device
   - Upload all files from `components/` to `/components/`
   - Upload `main.py` to root

## Configuration

Edit `components/app_config.py` to configure:

- **Pin assignments** (GPIO numbers)
- **Unit system** (Metric/USCS)
- **Safety limits** (temperature, pressure)
- **Actuator timing**
- **Debug flags**

Key configuration options:

```python
# Set to 1 for USCS (imperial), 0 for metric
UNITS_SELECTOR = 1

# Safety limits
MAX_PRESSURE_KGCM2 = 1.41  # ~20 psi safety ceiling
MAX_TEMP_C = 125.0          # Hard ceiling

# Enable heater control (set to True when ready)
HEAT_ENABLE = False

# Debug flags
DEBUG_I2C = False
DEBUG_SENSORS = False
DEBUG_CONTROL = False
```

## Running

### LCD Bare Test Mode

To test LCD only (no sensors, no control):

```python
# In main.py, set:
LCD_BARE_TEST = True
```

Then reset the ESP32 or run `main.py`.

### Full System Operation

To run with all features:

```python
# In main.py, set:
LCD_BARE_TEST = False
```

Then reset the ESP32 or run `main.py`.

## Module Overview

### Core Modules

- **app_config.py**: Central configuration - pin assignments, safety limits, units
- **main.py**: Entry point - initializes system and runs main loop

### Hardware Drivers

- **bus_i2c.py**: I2C bus initialization and communication
- **bus_spi.py**: SPI bus initialization for MAX31855
- **lcd_hd44780.py**: HD44780 LCD driver via PCF8574 I2C backpack
- **tc_max31855.py**: MAX31855 thermocouple amplifier driver

### Sensor & Control

- **sensors.py**: Unified sensor interface (temperature, pressure)
- **control.py**: Output control (SSR/heater, motor, alarm)

### Logic & Safety

- **brain.py**: Control logic and safety policy
  - Temperature/pressure monitoring
  - Safety limits enforcement
  - Heater control decisions
  - Runs in background thread

### Actuation

- **actuator.py**: Motor control state machine
  - Jog mode (manual control)
  - AUTO mode (flip-switch cycle)
  - Deadtime between direction changes
  - Watchdog timer
  - Runs in background thread

### User Interface

- **ui.py**: LCD display management
  - Status display
  - Temperature/pressure readings
  - SSR/motor state

### Initialization

- **init_seq.py**: System initialization sequence
  - I2C/SPI bus setup
  - LCD initialization
  - Sensor configuration
  - Control output setup
  - Sanity checks

## Differences from C Version

1. **Threading**: Uses `_thread` module instead of FreeRTOS tasks
2. **GPIO**: Uses `machine.Pin` instead of ESP-IDF GPIO API
3. **Timing**: Uses `time.sleep_ms()` instead of `vTaskDelay()`
4. **Error Handling**: Returns boolean success/failure instead of `esp_err_t`
5. **Logging**: Uses `print()` instead of `ESP_LOG*` macros
6. **Memory**: Automatic garbage collection vs manual memory management

## Hardware Requirements

- ESP32 development board
- 16x2 LCD with I2C backpack (PCF8574)
- MAX31855 thermocouple amplifier
- Pressure sensor (analog output)
- SSR for heater control
- Motor driver for actuator
- Alarm output
- Push buttons (2x)

## Pin Assignments (Default)

See `app_config.py` for complete pin definitions:

- **I2C**: SDA=21, SCL=22
- **SPI**: SCLK=18, MISO=19, MOSI=23, CS=27
- **ADC**: Pressure sensor on GPIO32
- **Outputs**: SSR=13, Motor FWD=25, Motor REV=26, Alarm=17
- **Inputs**: Button1=14, Button2=33

## Troubleshooting

### LCD not working
- Check I2C address (default 0x27, some use 0x3F)
- Verify wiring (SDA, SCL, power)
- Run I2C scan to detect devices

### Thermocouple shows NAN
- Check SPI wiring
- Verify MAX31855 chip select pin
- Ensure thermocouple is connected

### Import errors
- Make sure `/components` folder exists on ESP32
- Verify all `.py` files are uploaded
- Check file paths match

### Memory errors
- MicroPython has limited RAM
- Reduce debug output
- Simplify UI updates

## Development

The MicroPython modules maintain API compatibility with the C version where possible, making it easier to:

- Test algorithms on PC (with mock hardware)
- Rapid prototyping of control logic
- Educational use / code review

## Safety Notes

⚠️ **HEAT_ENABLE is False by default** - set to True only after thorough testing.

⚠️ **Review safety limits** in `app_config.py` before operating with heat/pressure.

⚠️ **Test all sensors** before enabling heater control.

## License

Same license as the main ESP32 Pressure Cooker project.
