"""
Brain module for ESP32 Pressure Cooker.
Central control logic for temperature/pressure control and safety policy.
MicroPython version.

NOTE FOR FUTURE PID IMPLEMENTATION:
This file is the home for temperature/pressure control and safety policy.
PID / bang-bang / safety cut-outs should live here, NOT in main or UI.

Brain decides:
  - When heat is allowed (SSR).
  - When/if the alarm should assert (over-temp, over-pressure, sensor fault).
  - Later: how/when to move the actuator.

All decisions should be based on:
  - Metric readings from sensors (C, kgcm2, etc.).
  - Internal state (phase of run, timers, etc.).

Sensor NAN or obviously invalid readings must always result in a safe state:
  - Heater off.
  - Alarm possibly ON (future work).
"""

import math
import time
import _thread
from sensors import sensors_read_tc_c, sensors_read_pressure_kgcm2
from control import control_set_ssr, control_set_alarm
import app_config as cfg

class Brain:
    """Brain control logic."""
    
    def __init__(self):
        self._ssr = False
        self._running = False
        
    def init(self):
        """Initialize brain module."""
        self._ssr = False
        
        # Ensure physical outputs start from a safe state
        control_set_ssr(False)
        control_set_alarm(False)
        
        return True
    
    def step_once(self):
        """
        Execute one control cycle.
        
        NOTE_FOR_FUTURE_PID:
          This is the ONLY place that should combine sensor readings
          (temperature + pressure) and decide heater/alarm state.
        
        TODO_FUTURE_PID:
          Replace this conservative pre-PID gate with real PID +
          safety rules, then remove this note.
        """
        # Metric-first readings; pressure is currently used only for hard safety ceiling
        t_c = sensors_read_tc_c()
        p_kg = sensors_read_pressure_kgcm2()
        
        have_temp = not math.isnan(t_c)
        allow_heat = False
        
        # ---- Temperature gate ----
        if have_temp:
            # Conservative pre-PID window:
            #   - Ignore <= 0 °C (sensor noise / unplugged)
            #   - Hard ceiling at MAX_TEMP_C (default 125 °C ~ 20 psi boiling water)
            if t_c > 0.0 and t_c < cfg.MAX_TEMP_C:
                allow_heat = True
        
        # ---- Pressure gate (safety ceiling) ----
        # NOTE_FOR_FUTURE_PID:
        #   In the pre-PID phase we apply a simple pressure ceiling:
        #     - If pressure is NAN (sensor not trusted) → no heat.
        #     - If pressure >= MAX_PRESSURE_KGCM2 → no heat.
        #
        # TODO_FUTURE_PID:
        #   Replace this with a richer safety policy (e.g. soft warning band,
        #   hard cut-out, hysteresis) once PID/safety logic is implemented.
        have_press = not math.isnan(p_kg)
        
        if not have_press:
            # If we cannot trust the pressure reading, fail safe
            allow_heat = False
        else:
            if p_kg >= cfg.MAX_PRESSURE_KGCM2:
                allow_heat = False
        
        if cfg.HEAT_ENABLE:
            # When HEAT_ENABLE=True, SSR follows the conservative allow_heat window
            self._ssr = allow_heat
        else:
            # Pre-PID phase: heater is globally disabled regardless of allow_heat
            self._ssr = False
        
        control_set_ssr(self._ssr)
        
        # Alarm remains fully managed by future PID / safety logic
        # TODO_FUTURE_PID:
        #   When safety rules are implemented, call control_set_alarm(...)
        #   from here based on over-temp / over-pressure / sensor faults.
    
    def get_ssr(self):
        """Get current SSR state."""
        return self._ssr
    
    def task_start(self):
        """Start brain task in a separate thread."""
        self.init()
        self._running = True
        _thread.start_new_thread(self._task_loop, ())
        return True
    
    def task_stop(self):
        """Stop brain task."""
        self._running = False
    
    def _task_loop(self):
        """Brain task loop (runs in separate thread)."""
        while self._running:
            self.step_once()
            time.sleep_ms(200)  # 200ms cycle time


# Global singleton instance
_brain = Brain()

def brain_init():
    """Initialize brain module."""
    return _brain.init()

def brain_step_once():
    """Execute one brain control cycle."""
    _brain.step_once()

def brain_task_start():
    """Start brain task."""
    return _brain.task_start()

def brain_task_stop():
    """Stop brain task."""
    _brain.task_stop()

def brain_get_ssr():
    """Get current SSR state."""
    return _brain.get_ssr()
