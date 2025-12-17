"""
A320 Overhead Panel Bridge - ULTRA-FAST VERSION v3.0
ZERO delays, instant ESP32 updates
"""

import sys
import serial
import json
import time
import logging
from typing import Dict, Tuple
from threading import Thread, Lock

try:
    from simconnect_mobiflight import SimConnectMobiFlight
    from mobiflight_variable_requests import MobiFlightVariableRequests
except ImportError:
    print("ERROR: MobiFlight files not found!")
    sys.exit(1)

# ============================================================================
# CONFIGURATION
# ============================================================================

SERIAL_PORT = 'COM3'
BAUD_RATE = 115200
CONFIG_FILE = 'overhead_config.json'
FAST_UPDATE_RATE = 0.05  # 20 Hz - FAST polling

# Color codes
COLOR_OFF = 0
COLOR_AMBER = 1
COLOR_GREEN = 2
COLOR_CYAN = 3
COLOR_WHITE = 4

# ============================================================================
# DARK COCKPIT LOGIC
# ============================================================================

class DarkCockpitLogic:
    
    @staticmethod
    def calculate_battery(switch_auto: float, has_fault: float) -> Tuple[int, int]:
        if has_fault == 1:
            return (COLOR_AMBER, COLOR_OFF)
        elif switch_auto == 0:
            return (COLOR_OFF, COLOR_WHITE)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_ext_power(upper: float, lower: float) -> Tuple[int, int]:
        if lower == 1:
            return (COLOR_OFF, COLOR_WHITE)
        elif upper == 1:
            return (COLOR_GREEN, COLOR_OFF)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_fuel_pump(switch_auto: float, has_fault: float) -> Tuple[int, int]:
        if has_fault == 1:
            return (COLOR_AMBER, COLOR_OFF)
        elif switch_auto == 0:
            return (COLOR_OFF, COLOR_WHITE)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_apu_master(on: float, has_fault: float) -> Tuple[int, int]:
        if has_fault == 1:
            return (COLOR_AMBER, COLOR_OFF)
        elif on == 1:
            return (COLOR_OFF, COLOR_CYAN)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_apu_start(on: float, available: float) -> Tuple[int, int]:
        if available == 1:
            return (COLOR_GREEN, COLOR_OFF)
        elif on == 1:
            return (COLOR_OFF, COLOR_CYAN)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_pack(on: float, has_fault: float) -> Tuple[int, int]:
        if has_fault == 1:
            return (COLOR_AMBER, COLOR_OFF)
        elif on == 0:
            return (COLOR_OFF, COLOR_WHITE)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_anti_ice(on: float, has_fault: float) -> Tuple[int, int]:
        if has_fault == 1:
            return (COLOR_AMBER, COLOR_OFF)
        elif on == 1:
            return (COLOR_OFF, COLOR_CYAN)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_oxygen(on: float) -> Tuple[int, int]:
        if on == 1:
            return (COLOR_OFF, COLOR_WHITE)
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    @staticmethod
    def calculate_gpws(off: float, has_fault: float) -> Tuple[int, int]:
        if has_fault == 1:
            return (COLOR_AMBER, COLOR_OFF)
        elif off == 1:
            return (COLOR_OFF, COLOR_WHITE)
        else:
            return (COLOR_OFF, COLOR_OFF)

# ============================================================================
# ULTRA-FAST OVERHEAD BRIDGE
# ============================================================================

class OverheadBridge:
    
    def __init__(self, serial_port: str, config_file: str):
        self.serial_port = serial_port
        self.config_file = config_file
        
        with open(config_file, 'r') as f:
            self.config = json.load(f)
        
        self.serial = None
        self.sm = None
        self.vr = None
        
        self.button_states = {}
        self.var_registry = {}
        self.var_cache = {}
        self.state_lock = Lock()
        
        self.logic = DarkCockpitLogic()
        self.running = False
        
        logging.basicConfig(
            level=logging.INFO,
            format='%(asctime)s [%(levelname)s] %(message)s',
            datefmt='%H:%M:%S'
        )
        self.logger = logging.getLogger(__name__)
    
    def connect(self):
        print("")
        print("=" * 70)
        print("  ███╗   ██╗███████╗██╗    ██╗    ██╗   ██╗██████╗  ██████╗ ")
        print("  ████╗  ██║██╔════╝██║    ██║    ██║   ██║╚════██╗██╔═████╗")
        print("  ██╔██╗ ██║█████╗  ██║ █╗ ██║    ██║   ██║ █████╔╝██║██╔██║")
        print("  ██║╚██╗██║██╔══╝  ██║███╗██║    ╚██╗ ██╔╝██╔═══╝ ████╔╝██║")
        print("  ██║ ╚████║███████╗╚███╔███╔╝     ╚████╔╝ ███████╗╚██████╔╝")
        print("  ╚═╝  ╚═══╝╚══════╝ ╚══╝╚══╝       ╚═══╝  ╚══════╝ ╚═════╝ ")
        print("")
        print("  A320 OVERHEAD BRIDGE - v3.0 ULTRA-FAST - NO DELAYS")
        print("=" * 70)
        print("")
        
        try:
            self.serial = serial.Serial(self.serial_port, BAUD_RATE, timeout=0.01)
            time.sleep(1.5)
            self.logger.info(f"✓ ESP32 connected on {self.serial_port}")
        except Exception as e:
            self.logger.error(f"✗ ESP32 connection failed: {e}")
            return False
        
        try:
            self.sm = SimConnectMobiFlight()
            self.vr = MobiFlightVariableRequests(self.sm)
            self.vr.clear_sim_variables()
            self.logger.info("✓ SimConnect + MobiFlight WASM connected")
        except Exception as e:
            self.logger.error(f"✗ SimConnect connection failed: {e}")
            return False
        
        return True
    
    def register_all_variables(self):
        self.logger.info("")
        self.logger.info("Registering variables (FAST mode)...")

        registered_vars = set()
        count = 0

        for button_id, button_config in self.config['buttons'].items():
            state_vars = button_config['state_vars']
            self.var_registry[button_id] = {}

            for var_name, var_code in state_vars.items():
                if var_code not in registered_vars:
                    try:
                        # FAST: Register without waiting for value
                        self.vr.register(var_code)
                        registered_vars.add(var_code)
                        count += 1
                    except:
                        pass

                self.var_registry[button_id][var_name] = var_code

        # Give WASM module a moment to process registrations
        time.sleep(0.5)

        self.logger.info(f"✓ Registered {count} variables in <1 second")
        self.logger.info("")
    
    def poll_all_variables_fast(self):
        """Ultra-fast polling - no delays"""
        with self.state_lock:
            for button_id, vars_dict in self.var_registry.items():
                if button_id not in self.var_cache:
                    self.var_cache[button_id] = {}
                
                for var_name, var_code in vars_dict.items():
                    try:
                        self.var_cache[button_id][var_name] = self.vr.get(var_code)
                    except:
                        self.var_cache[button_id][var_name] = 0.0
    
    def calculate_button_state(self, button_id: str) -> Tuple[int, int]:
        button_config = self.config['buttons'][button_id]
        logic_type = button_config['logic']['type']
        
        with self.state_lock:
            sim_values = self.var_cache.get(button_id, {})
        
        if logic_type == 'battery':
            return self.logic.calculate_battery(
                sim_values.get('switch', 0),
                sim_values.get('fault', 0)
            )
        elif logic_type == 'ext_power':
            return self.logic.calculate_ext_power(
                sim_values.get('upper', 0),
                sim_values.get('lower', 0)
            )
        elif logic_type == 'fuel_pump':
            return self.logic.calculate_fuel_pump(
                sim_values.get('switch', 0),
                sim_values.get('fault', 0)
            )
        elif logic_type == 'apu_master':
            return self.logic.calculate_apu_master(
                sim_values.get('on', 0),
                sim_values.get('fault', 0)
            )
        elif logic_type == 'apu_start':
            return self.logic.calculate_apu_start(
                sim_values.get('on', 0),
                sim_values.get('available', 0)
            )
        elif logic_type == 'apu_bleed':
            return self.logic.calculate_apu_master(
                sim_values.get('on', 0),
                sim_values.get('fault', 0)
            )
        elif logic_type == 'pack':
            return self.logic.calculate_pack(
                sim_values.get('on', 0),
                sim_values.get('fault', 0)
            )
        elif logic_type == 'anti_ice':
            return self.logic.calculate_anti_ice(
                sim_values.get('on', 0),
                sim_values.get('fault', 0)
            )
        elif logic_type == 'oxygen':
            return self.logic.calculate_oxygen(
                sim_values.get('on', 0)
            )
        elif logic_type == 'gpws':
            return self.logic.calculate_gpws(
                sim_values.get('off', 0),
                sim_values.get('fault', 0)
            )
        else:
            return (COLOR_OFF, COLOR_OFF)
    
    def handle_esp32_input(self):
        """Handle button presses - NON-BLOCKING"""
        while self.serial.in_waiting > 0:
            try:
                line = self.serial.readline().decode('utf-8', errors='ignore').strip()
                if line:
                    data = json.loads(line)
                    
                    if data.get('event') == 'BUTTON_PRESS':
                        button_id = data.get('button_id')
                        # Execute in separate thread for zero blocking
                        Thread(target=self.execute_button_command, args=(button_id,), daemon=True).start()
                        
            except:
                pass
    
    def execute_button_command(self, button_id: str):
        """Execute button - INSTANT, no delays"""
        if button_id not in self.config['buttons']:
            return

        button_config = self.config['buttons'][button_id]
        execute_code = button_config['execute_code']

        try:
            # Send command to MobiFlight WASM
            self.vr.set(execute_code)

            # Force SimConnect to dispatch the command immediately
            for _ in range(5):  # Try multiple times to ensure send
                try:
                    if hasattr(self.sm, 'run') and callable(self.sm.run):
                        self.sm.run()
                except:
                    pass
                time.sleep(0.002)  # 2ms between dispatches

            self.logger.info(f"✓ {button_id}")

            # Force IMMEDIATE state check (3 rapid polls)
            for _ in range(3):
                self.poll_all_variables_fast()
                self.send_esp32_updates()
                time.sleep(0.03)  # Only 30ms between rapid checks
        except Exception as e:
            self.logger.error(f"✗ {button_id}: {e}")
    
    def send_esp32_updates(self):
        """Send updates - FAST, no delays"""
        updates = []
        
        for button_id in self.config['buttons'].keys():
            try:
                top_color, bot_color = self.calculate_button_state(button_id)
                
                current_state = (top_color, bot_color)
                if button_id not in self.button_states or self.button_states[button_id] != current_state:
                    self.button_states[button_id] = current_state
                    
                    updates.append({
                        "id": button_id,
                        "top_color": top_color,
                        "bot_color": bot_color
                    })
            except:
                pass
        
        if updates:
            message = {
                "type": "STATE_UPDATE",
                "updates": updates
            }
            
            try:
                json_str = json.dumps(message)
                self.serial.write((json_str + '\n').encode('utf-8'))
                self.serial.flush()  # Force immediate send
                self.logger.info(f"→ {len(updates)} updated")
            except:
                pass
    
    def polling_thread(self):
        """Background polling thread"""
        last_poll = time.time()

        while self.running:
            current_time = time.time()

            # Process SimConnect messages
            try:
                if hasattr(self.sm, 'run') and callable(self.sm.run):
                    self.sm.run()
            except:
                pass

            if current_time - last_poll >= FAST_UPDATE_RATE:
                self.poll_all_variables_fast()
                self.send_esp32_updates()
                last_poll = current_time

            time.sleep(0.001)  # 1ms sleep to prevent CPU spinning
    
    def run(self):
        if not self.connect():
            self.logger.error("Connection failed.")
            return
        
        self.register_all_variables()
        
        self.logger.info("Starting ULTRA-FAST monitor (20 Hz polling)...")
        self.logger.info("✓ ZERO delays on button press")
        self.logger.info("✓ Instant ESP32 updates")
        self.logger.info("")
        
        # Initial state
        self.poll_all_variables_fast()
        self.send_esp32_updates()
        
        # Start background polling
        self.running = True
        poll_thread = Thread(target=self.polling_thread, daemon=True)
        poll_thread.start()
        
        try:
            while True:
                # Process SimConnect messages in main loop too
                try:
                    if hasattr(self.sm, 'run') and callable(self.sm.run):
                        self.sm.run()
                except:
                    pass

                self.handle_esp32_input()
                time.sleep(0.001)  # 1ms - just to prevent CPU spinning

        except KeyboardInterrupt:
            self.logger.info("\nShutting down...")
            self.running = False
        finally:
            if self.serial:
                self.serial.close()
            if self.sm:
                self.sm.exit()

# ============================================================================
# MAIN
# ============================================================================

if __name__ == '__main__':
    bridge = OverheadBridge(
        serial_port=SERIAL_PORT,
        config_file=CONFIG_FILE
    )
    bridge.run()
