"""
Actuator module for ESP32 Pressure Cooker.
Manages motor control with deadtime, watchdog, and AUTO flip-switch cycle.
MicroPython version.
"""

import time
import _thread
from control import control_motor_forward, control_motor_reverse
import app_config as cfg

# Actuator states
ACT_IDLE = 0
ACT_MOVING_FWD = 1      # FWD = retract (GPIO25)
ACT_MOVING_REV = 2      # REV = extend (GPIO26)
ACT_DEADTIME = 3
ACT_AUTO_EXTEND = 4     # Flip cycle phase 1
ACT_AUTO_RETRACT = 5    # Flip cycle phase 2

class Actuator:
    """Actuator control with state machine."""
    
    def __init__(self):
        self.state = ACT_IDLE
        self.fwd = False
        self.rev = False
        self.elapsed_ms = 0
        self.last_dt_ms = 0
        self.dead_ms = 0
        self.phase_remaining_ms = 0
        self._running = False
        
    def init(self):
        """Initialize actuator module."""
        self.state = ACT_IDLE
        self.fwd = False
        self.rev = False
        self.elapsed_ms = 0
        self.last_dt_ms = 0
        self.dead_ms = 0
        self.phase_remaining_ms = 0
        self._drive(False, False)
        return True
    
    def _drive(self, fwd, rev):
        """Drive motor with mutual exclusion."""
        # Mutual exclusion + hardware updates
        if fwd and rev:
            fwd = False
            rev = False
        
        control_motor_reverse(False)
        control_motor_forward(False)
        
        if fwd:
            control_motor_forward(True)
        if rev:
            control_motor_reverse(True)
        
        self.fwd = fwd
        self.rev = rev
    
    def estop(self):
        """Emergency stop."""
        self._drive(False, False)
        self.state = ACT_IDLE
        self.elapsed_ms = 0
        self.phase_remaining_ms = 0
    
    def stop(self):
        """Normal stop."""
        if self.state in (ACT_MOVING_FWD, ACT_MOVING_REV, 
                         ACT_AUTO_EXTEND, ACT_AUTO_RETRACT):
            self.last_dt_ms = self.elapsed_ms
        
        self._drive(False, False)
        self.state = ACT_IDLE
        self.elapsed_ms = 0
        self.phase_remaining_ms = 0
    
    def _start_dir(self, fwd):
        """Start movement in direction with deadtime check."""
        # Direction change → deadtime
        if (fwd and self.rev) or (not fwd and self.fwd):
            self._drive(False, False)
            self.state = ACT_DEADTIME
            self.dead_ms = cfg.ACTUATOR_DEADTIME_MS
            return
        
        self._drive(fwd, not fwd)
        self.elapsed_ms = 0
        self.state = ACT_MOVING_FWD if fwd else ACT_MOVING_REV
    
    def jog_fwd_start(self):
        """Start jog forward (retract, GPIO25)."""
        self._start_dir(True)
    
    def jog_rev_start(self):
        """Start jog reverse (extend, GPIO26)."""
        self._start_dir(False)
    
    def flip_switch(self):
        """
        Begin AUTO: phase 1 = EXTEND (REV pin, GPIO26) for ACT_EXTEND_MS.
        Default position is fully retracted, so first go extend.
        """
        # Ensure motor is idle before starting
        self.stop()
        self._drive(False, False)
        self.state = ACT_AUTO_EXTEND
        self.elapsed_ms = 0
        self.phase_remaining_ms = cfg.ACT_EXTEND_MS
        # Kick direction now
        self._drive(False, True)  # REV=extend
    
    def tick_20ms(self):
        """State machine tick (call every ~20ms)."""
        if self.state == ACT_IDLE:
            pass
        
        elif self.state == ACT_DEADTIME:
            if self.dead_ms > 20:
                self.dead_ms -= 20
            else:
                self.dead_ms = 0
                if self.phase_remaining_ms > 0:
                    # Start retract phase now
                    self._drive(True, False)  # FWD = retract
                    self.state = ACT_AUTO_RETRACT
                    self.elapsed_ms = 0
                else:
                    self.state = ACT_IDLE
        
        elif self.state in (ACT_MOVING_FWD, ACT_MOVING_REV):
            self.elapsed_ms += 20
            if self.elapsed_ms >= cfg.ACTUATOR_MAXRUN_MS:
                if cfg.DEBUG_CONTROL:
                    print(f"ACT: Watchdog stop after {self.elapsed_ms} ms")
                self.stop()
        
        elif self.state == ACT_AUTO_EXTEND:
            self.elapsed_ms += 20
            if self.elapsed_ms >= cfg.ACTUATOR_MAXRUN_MS:
                if cfg.DEBUG_CONTROL:
                    print(f"ACT: AUTO extend watchdog stop @{self.elapsed_ms} ms")
                self.stop()
            elif self.elapsed_ms >= self.phase_remaining_ms:
                # Finished extend → deadtime → prep retract
                self._drive(False, False)
                self.state = ACT_DEADTIME
                self.dead_ms = cfg.ACTUATOR_DEADTIME_MS
                self.phase_remaining_ms = cfg.ACT_RETRACT_MS
                self.elapsed_ms = 0
        
        elif self.state == ACT_AUTO_RETRACT:
            self.elapsed_ms += 20
            if self.elapsed_ms >= cfg.ACTUATOR_MAXRUN_MS:
                if cfg.DEBUG_CONTROL:
                    print(f"ACT: AUTO retract watchdog stop @{self.elapsed_ms} ms")
                self.stop()
            elif self.elapsed_ms >= self.phase_remaining_ms:
                self.stop()
    
    def get_status(self):
        """
        Get actuator status.
        
        Returns:
            dict with state, fwd_on, rev_on, run_ms, last_dt_ms
        """
        return {
            'state': self.state,
            'fwd_on': self.fwd,
            'rev_on': self.rev,
            'run_ms': self.elapsed_ms,
            'last_dt_ms': self.last_dt_ms
        }
    
    def is_auto_running(self):
        """Check if AUTO cycle is running."""
        return self.state in (ACT_AUTO_EXTEND, ACT_AUTO_RETRACT)
    
    def is_busy(self):
        """Check if actuator is busy (any non-idle state)."""
        return self.state != ACT_IDLE
    
    def task_start(self):
        """Start actuator task in separate thread."""
        self.init()
        self._running = True
        _thread.start_new_thread(self._task_loop, ())
        return True
    
    def task_stop(self):
        """Stop actuator task."""
        self._running = False
    
    def _task_loop(self):
        """Actuator task loop (runs in separate thread)."""
        while self._running:
            self.tick_20ms()
            time.sleep_ms(20)


# Global singleton instance
_actuator = Actuator()

def actuator_init():
    """Initialize actuator module."""
    return _actuator.init()

def actuator_estop():
    """Emergency stop."""
    _actuator.estop()

def actuator_stop():
    """Normal stop."""
    _actuator.stop()

def actuator_jog_fwd_start():
    """Start jog forward (retract)."""
    _actuator.jog_fwd_start()

def actuator_jog_rev_start():
    """Start jog reverse (extend)."""
    _actuator.jog_rev_start()

def actuator_flip_switch():
    """Start AUTO flip-switch cycle."""
    _actuator.flip_switch()

def actuator_tick_20ms():
    """Tick state machine."""
    _actuator.tick_20ms()

def actuator_get_status():
    """Get actuator status."""
    return _actuator.get_status()

def actuator_is_auto_running():
    """Check if AUTO is running."""
    return _actuator.is_auto_running()

def actuator_is_busy():
    """Check if actuator is busy."""
    return _actuator.is_busy()

def actuator_task_start():
    """Start actuator task."""
    return _actuator.task_start()

def actuator_task_stop():
    """Stop actuator task."""
    _actuator.task_stop()
