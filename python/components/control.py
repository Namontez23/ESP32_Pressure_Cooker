"""
Control module for ESP32 Pressure Cooker.
Manages SSR (heater), motor (actuator), and alarm outputs.
MicroPython version.
"""

from machine import Pin
import app_config as cfg

class Control:
    """Hardware control for outputs (SSR, motor, alarm)."""
    
    def __init__(self):
        self._ssr = False
        self._alarm = False
        self._fwd = False
        self._rev = False
        
        # GPIO pins (initialized in init())
        self._ssr_pin = None
        self._alarm_pin = None
        self._motor_fwd_pin = None
        self._motor_rev_pin = None
        
    def _set_out_active(self, pin, on, active_high):
        """Set output pin based on active-high/low polarity."""
        level = (1 if on else 0) if active_high else (0 if on else 1)
        pin.value(level)
    
    def init(self):
        """Initialize control outputs."""
        # Configure all outputs
        self._ssr_pin = Pin(cfg.SSR_GPIO, Pin.OUT)
        self._motor_fwd_pin = Pin(cfg.MOTOR_FWD_GPIO, Pin.OUT)
        self._motor_rev_pin = Pin(cfg.MOTOR_REV_GPIO, Pin.OUT)
        self._alarm_pin = Pin(cfg.ALARM_GPIO, Pin.OUT)
        
        # Force all to known-safe idle state (OFF)
        self._ssr = False
        self._alarm = False
        self._fwd = False
        self._rev = False
        
        self._set_out_active(self._ssr_pin, self._ssr, cfg.SSR_ACTIVE_HIGH)
        self._set_out_active(self._alarm_pin, self._alarm, cfg.ALARM_ACTIVE_HIGH)
        self._motor_fwd_pin.value(0)
        self._motor_rev_pin.value(0)
        
        return True
    
    def set_ssr(self, on):
        """Set SSR (heater) state."""
        self._ssr = on
        self._set_out_active(self._ssr_pin, self._ssr, cfg.SSR_ACTIVE_HIGH)
        if cfg.DEBUG_CONTROL:
            print(f"CTRL: SSR={on}")
    
    def set_alarm(self, on):
        """Set alarm state."""
        self._alarm = on
        self._set_out_active(self._alarm_pin, self._alarm, cfg.ALARM_ACTIVE_HIGH)
        if cfg.DEBUG_CONTROL:
            print(f"CTRL: ALARM={on}")
    
    def motor_forward(self, on):
        """
        Set motor forward (retract).
        Mutually exclusive with reverse.
        """
        if on:
            self._rev = False
            self._motor_rev_pin.value(0)
        self._fwd = on
        self._motor_fwd_pin.value(1 if on else 0)
        if cfg.DEBUG_CONTROL:
            print(f"CTRL: MOTOR FWD={on} REV=0")
    
    def motor_reverse(self, on):
        """
        Set motor reverse (extend).
        Mutually exclusive with forward.
        """
        if on:
            self._fwd = False
            self._motor_fwd_pin.value(0)
        self._rev = on
        self._motor_rev_pin.value(1 if on else 0)
        if cfg.DEBUG_CONTROL:
            print(f"CTRL: MOTOR FWD=0 REV={on}")
    
    def get_ssr(self):
        """Get current SSR state."""
        return self._ssr
    
    def get_alarm(self):
        """Get current alarm state."""
        return self._alarm


# Global singleton instance
_control = Control()

def control_init():
    """Initialize control module."""
    return _control.init()

def control_set_ssr(on):
    """Set SSR state."""
    _control.set_ssr(on)

def control_set_alarm(on):
    """Set alarm state."""
    _control.set_alarm(on)

def control_motor_forward(on):
    """Set motor forward."""
    _control.motor_forward(on)

def control_motor_reverse(on):
    """Set motor reverse."""
    _control.motor_reverse(on)

def control_get_ssr():
    """Get SSR state."""
    return _control.get_ssr()

def control_get_alarm():
    """Get alarm state."""
    return _control.get_alarm()
