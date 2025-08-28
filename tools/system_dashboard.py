#!/usr/bin/env python3
"""
Open Android OS System Integration Dashboard

Real-time monitoring dashboard for the complete OAOS system,
showing service status, health metrics, and integration status.

Requirements: 5.4, 6.4
"""

import os
import sys
import time
import json
import socket
import struct
import threading
from datetime import datetime
from pathlib import Path

try:
    import curses
    CURSES_AVAILABLE = True
except ImportError:
    CURSES_AVAILABLE = False

class OAOSSystemDashboard:
    def __init__(self):
        self.running = True
        self.services = {}
        self.system_health = {}
        self.error_reports = []
        self.log_entries = []
        self.update_interval = 2  # seconds
        
        # Service definitions
        self.service_names = [
            "init", "hal", "privacy_manager", "security_manager", 
            "update_manager", "package_manager", "launcher", "settings",
            "file_manager", "ui_framework", "native_api", "microg",
            "compatibility", "backup", "migration_tools", "performance"
        ]
        
        self.service_priorities = {
            "init": "CRITICAL",
            "hal": "CRITICAL", 
            "privacy_manager": "HIGH",
            "security_manager": "HIGH",
            "update_manager": "HIGH",
            "package_manager": "NORMAL",
            "ui_framework": "NORMAL",
            "native_api": "NORMAL",
            "microg": "NORMAL",
            "compatibility": "NORMAL",
            "backup": "NORMAL",
            "performance": "NORMAL",
            "launcher": "LOW",
            "settings": "LOW",
            "file_manager": "LOW",
            "migration_tools": "LOW"
        }
    
    def connect_to_system_integration(self):
        """Connect to the system integration manager via IPC"""
        try:
            sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            sock.connect("/var/run/oaos/system_integration.sock")
            return sock
        except Exception as e:
            return None
    
    def get_system_status(self):
        """Get current system status from integration manager"""
        sock = self.connect_to_system_integration()
        if not sock:
            return False
        
        try:
            # Send health check request
            msg_type = 8  # OAOS_IPC_MSG_HEALTH_CHECK
            header = struct.pack("IIII", msg_type, 0, 0, 0)  # type, source, dest, payload_size
            sock.send(header)
            
            # Receive health response
            response = sock.recv(1024)
            if len(response) >= 32:  # Minimum health structure size
                # Parse basic health info (simplified)
                self.system_health = {
                    'system_healthy': True,
                    'total_services': len(self.service_names),
                    'running_services': 0,
                    'error_services': 0,
                    'uptime': int(time.time()),
                    'last_update': datetime.now()
                }
            
            sock.close()
            return True
            
        except Exception as e:
            if sock:
                sock.close()
            return False
    
    def get_service_status(self, service_name):
        """Get status of a specific service"""
        # Check if service process is running
        try:
            # Look for service process
            import subprocess
            result = subprocess.run(['pgrep', '-f', service_name], 
                                  capture_output=True, text=True)
            
            if result.returncode == 0:
                pid = int(result.stdout.strip().split('\n')[0])
                return {
                    'name': service_name,
                    'state': 'RUNNING',
                    'pid': pid,
                    'priority': self.service_priorities.get(service_name, 'NORMAL'),
                    'uptime': 0,  # Would need to calculate from process start time
                    'memory_mb': 0,  # Would need to get from /proc/pid/status
                    'cpu_percent': 0.0
                }
            else:
                return {
                    'name': service_name,
                    'state': 'STOPPED',
                    'pid': 0,
                    'priority': self.service_priorities.get(service_name, 'NORMAL'),
                    'uptime': 0,
                    'memory_mb': 0,
                    'cpu_percent': 0.0
                }
        except Exception:
            return {
                'name': service_name,
                'state': 'UNKNOWN',
                'pid': 0,
                'priority': self.service_priorities.get(service_name, 'NORMAL'),
                'uptime': 0,
                'memory_mb': 0,
                'cpu_percent': 0.0
            }
    
    def get_system_resources(self):
        """Get system resource information"""
        resources = {
            'cpu_percent': 0.0,
            'memory_total_mb': 0,
            'memory_used_mb': 0,
            'memory_percent': 0.0,
            'disk_total_gb': 0,
            'disk_used_gb': 0,
            'disk_percent': 0.0,
            'load_average': [0.0, 0.0, 0.0]
        }
        
        try:
            # Get memory info
            with open('/proc/meminfo', 'r') as f:
                meminfo = f.read()
                for line in meminfo.split('\n'):
                    if line.startswith('MemTotal:'):
                        resources['memory_total_mb'] = int(line.split()[1]) // 1024
                    elif line.startswith('MemAvailable:'):
                        available_mb = int(line.split()[1]) // 1024
                        resources['memory_used_mb'] = resources['memory_total_mb'] - available_mb
            
            if resources['memory_total_mb'] > 0:
                resources['memory_percent'] = (resources['memory_used_mb'] / resources['memory_total_mb']) * 100
            
            # Get load average
            with open('/proc/loadavg', 'r') as f:
                load_data = f.read().split()
                resources['load_average'] = [float(load_data[0]), float(load_data[1]), float(load_data[2])]
            
            # Get disk info
            import shutil
            total, used, free = shutil.disk_usage('/')
            resources['disk_total_gb'] = total // (1024**3)
            resources['disk_used_gb'] = used // (1024**3)
            if total > 0:
                resources['disk_percent'] = (used / total) * 100
                
        except Exception as e:
            pass
        
        return resources
    
    def update_data(self):
        """Update all dashboard data"""
        # Update system status
        self.get_system_status()
        
        # Update service statuses
        running_count = 0
        error_count = 0
        
        for service_name in self.service_names:
            status = self.get_service_status(service_name)
            self.services[service_name] = status
            
            if status['state'] == 'RUNNING':
                running_count += 1
            elif status['state'] == 'ERROR':
                error_count += 1
        
        # Update system health
        self.system_health.update({
            'running_services': running_count,
            'error_services': error_count,
            'system_healthy': error_count == 0 and running_count >= len(self.service_names) * 0.8
        })
        
        # Get system resources
        self.system_resources = self.get_system_resources()
    
    def print_text_dashboard(self):
        """Print dashboard to console (fallback when curses not available)"""
        os.system('clear' if os.name == 'posix' else 'cls')
        
        print("=" * 80)
        print("🚀 OPEN ANDROID OS SYSTEM INTEGRATION DASHBOARD")
        print("=" * 80)
        print(f"Last Update: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        print()
        
        # System Health Overview
        health_status = "🟢 HEALTHY" if self.system_health.get('system_healthy', False) else "🔴 UNHEALTHY"
        print(f"System Status: {health_status}")
        print(f"Services: {self.system_health.get('running_services', 0)}/{self.system_health.get('total_services', 0)} running")
        print(f"Errors: {self.system_health.get('error_services', 0)}")
        print()
        
        # System Resources
        if hasattr(self, 'system_resources'):
            res = self.system_resources
            print("📊 SYSTEM RESOURCES")
            print("-" * 40)
            print(f"Memory: {res['memory_used_mb']:,} MB / {res['memory_total_mb']:,} MB ({res['memory_percent']:.1f}%)")
            print(f"Disk:   {res['disk_used_gb']:,} GB / {res['disk_total_gb']:,} GB ({res['disk_percent']:.1f}%)")
            print(f"Load:   {res['load_average'][0]:.2f}, {res['load_average'][1]:.2f}, {res['load_average'][2]:.2f}")
            print()
        
        # Service Status
        print("🛠️ SERVICE STATUS")
        print("-" * 80)
        print(f"{'Service':<20} {'Priority':<10} {'State':<10} {'PID':<8} {'Memory':<10}")
        print("-" * 80)
        
        # Group services by priority
        priority_order = ['CRITICAL', 'HIGH', 'NORMAL', 'LOW']
        for priority in priority_order:
            for service_name, status in self.services.items():
                if status['priority'] == priority:
                    state_icon = {
                        'RUNNING': '🟢',
                        'STOPPED': '🔴', 
                        'ERROR': '❌',
                        'UNKNOWN': '⚪'
                    }.get(status['state'], '⚪')
                    
                    print(f"{service_name:<20} {status['priority']:<10} {state_icon} {status['state']:<8} "
                          f"{status['pid']:<8} {status['memory_mb']:<10}")
        
        print()
        print("Press Ctrl+C to exit")
    
    def run_curses_dashboard(self, stdscr):
        """Run dashboard with curses interface"""
        curses.curs_set(0)  # Hide cursor
        stdscr.nodelay(1)   # Non-blocking input
        stdscr.timeout(100) # Refresh timeout
        
        # Color pairs
        curses.start_color()
        curses.init_pair(1, curses.COLOR_GREEN, curses.COLOR_BLACK)   # Healthy/Running
        curses.init_pair(2, curses.COLOR_RED, curses.COLOR_BLACK)     # Error/Stopped
        curses.init_pair(3, curses.COLOR_YELLOW, curses.COLOR_BLACK)  # Warning
        curses.init_pair(4, curses.COLOR_CYAN, curses.COLOR_BLACK)    # Info
        curses.init_pair(5, curses.COLOR_WHITE, curses.COLOR_BLACK)   # Normal
        
        while self.running:
            stdscr.clear()
            height, width = stdscr.getmaxyx()
            
            # Title
            title = "🚀 OPEN ANDROID OS SYSTEM INTEGRATION DASHBOARD"
            stdscr.addstr(0, (width - len(title)) // 2, title, curses.color_pair(4) | curses.A_BOLD)
            
            # Timestamp
            timestamp = f"Last Update: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}"
            stdscr.addstr(1, (width - len(timestamp)) // 2, timestamp)
            
            # System Health
            y = 3
            health_status = "🟢 HEALTHY" if self.system_health.get('system_healthy', False) else "🔴 UNHEALTHY"
            color = curses.color_pair(1) if self.system_health.get('system_healthy', False) else curses.color_pair(2)
            stdscr.addstr(y, 2, f"System Status: {health_status}", color | curses.A_BOLD)
            
            y += 1
            stdscr.addstr(y, 2, f"Services: {self.system_health.get('running_services', 0)}/{self.system_health.get('total_services', 0)} running")
            
            y += 1
            error_count = self.system_health.get('error_services', 0)
            error_color = curses.color_pair(2) if error_count > 0 else curses.color_pair(5)
            stdscr.addstr(y, 2, f"Errors: {error_count}", error_color)
            
            # System Resources
            if hasattr(self, 'system_resources'):
                y += 2
                stdscr.addstr(y, 2, "📊 SYSTEM RESOURCES", curses.color_pair(4) | curses.A_BOLD)
                y += 1
                stdscr.addstr(y, 2, "-" * 40)
                
                res = self.system_resources
                y += 1
                mem_color = curses.color_pair(2) if res['memory_percent'] > 90 else curses.color_pair(3) if res['memory_percent'] > 75 else curses.color_pair(1)
                stdscr.addstr(y, 2, f"Memory: {res['memory_used_mb']:,} MB / {res['memory_total_mb']:,} MB ({res['memory_percent']:.1f}%)", mem_color)
                
                y += 1
                disk_color = curses.color_pair(2) if res['disk_percent'] > 95 else curses.color_pair(3) if res['disk_percent'] > 85 else curses.color_pair(1)
                stdscr.addstr(y, 2, f"Disk:   {res['disk_used_gb']:,} GB / {res['disk_total_gb']:,} GB ({res['disk_percent']:.1f}%)", disk_color)
                
                y += 1
                load_color = curses.color_pair(2) if res['load_average'][0] > 4 else curses.color_pair(3) if res['load_average'][0] > 2 else curses.color_pair(1)
                stdscr.addstr(y, 2, f"Load:   {res['load_average'][0]:.2f}, {res['load_average'][1]:.2f}, {res['load_average'][2]:.2f}", load_color)
            
            # Service Status
            y += 2
            stdscr.addstr(y, 2, "🛠️ SERVICE STATUS", curses.color_pair(4) | curses.A_BOLD)
            y += 1
            stdscr.addstr(y, 2, "-" * 70)
            y += 1
            stdscr.addstr(y, 2, f"{'Service':<20} {'Priority':<10} {'State':<10} {'PID':<8}")
            y += 1
            stdscr.addstr(y, 2, "-" * 70)
            
            # Services by priority
            priority_order = ['CRITICAL', 'HIGH', 'NORMAL', 'LOW']
            for priority in priority_order:
                for service_name, status in self.services.items():
                    if status['priority'] == priority and y < height - 3:
                        y += 1
                        
                        state_color = {
                            'RUNNING': curses.color_pair(1),
                            'STOPPED': curses.color_pair(2),
                            'ERROR': curses.color_pair(2),
                            'UNKNOWN': curses.color_pair(3)
                        }.get(status['state'], curses.color_pair(5))
                        
                        state_icon = {
                            'RUNNING': '🟢',
                            'STOPPED': '🔴',
                            'ERROR': '❌', 
                            'UNKNOWN': '⚪'
                        }.get(status['state'], '⚪')
                        
                        service_line = f"{service_name:<20} {status['priority']:<10} {state_icon} {status['state']:<8} {status['pid']:<8}"
                        stdscr.addstr(y, 2, service_line, state_color)
            
            # Instructions
            if height > 25:
                stdscr.addstr(height - 2, 2, "Press 'q' to quit, 'r' to refresh", curses.color_pair(5))
            
            stdscr.refresh()
            
            # Handle input
            key = stdscr.getch()
            if key == ord('q') or key == ord('Q'):
                self.running = False
                break
            elif key == ord('r') or key == ord('R'):
                self.update_data()
            
            # Auto-refresh every update_interval seconds
            time.sleep(self.update_interval)
            self.update_data()
    
    def run(self):
        """Run the dashboard"""
        print("Starting OAOS System Integration Dashboard...")
        
        # Initial data update
        self.update_data()
        
        if CURSES_AVAILABLE:
            try:
                curses.wrapper(self.run_curses_dashboard)
            except KeyboardInterrupt:
                pass
        else:
            print("Curses not available, using text mode...")
            try:
                while self.running:
                    self.print_text_dashboard()
                    time.sleep(self.update_interval)
                    self.update_data()
            except KeyboardInterrupt:
                pass
        
        print("\nDashboard stopped.")

def main():
    if len(sys.argv) > 1 and sys.argv[1] == '--help':
        print("OAOS System Integration Dashboard")
        print("Usage: python3 system_dashboard.py")
        print()
        print("Real-time monitoring of OAOS system services and health.")
        print("Press 'q' to quit, 'r' to refresh manually.")
        return
    
    dashboard = OAOSSystemDashboard()
    dashboard.run()

if __name__ == "__main__":
    main()