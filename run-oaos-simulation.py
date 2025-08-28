#!/usr/bin/env python3
"""
OAOS Simulation Runner
Runs OAOS services in simulation mode for testing and demonstration
"""

import os
import sys
import time
import threading
import json
from datetime import datetime
from pathlib import Path

class OAOSSimulation:
    def __init__(self):
        self.services = {}
        self.running = True
        self.service_configs = {
            'init': {'priority': 1, 'description': 'System initialization'},
            'hal': {'priority': 2, 'description': 'Hardware abstraction layer'},
            'privacy_manager': {'priority': 3, 'description': 'Privacy management'},
            'security_manager': {'priority': 3, 'description': 'Security management'},
            'system_integration_manager': {'priority': 4, 'description': 'System integration'},
            'package_manager': {'priority': 5, 'description': 'Package management'},
            'update_manager': {'priority': 5, 'description': 'System updates'},
            'ui_framework': {'priority': 6, 'description': 'UI framework'},
            'launcher': {'priority': 7, 'description': 'System launcher'},
            'settings': {'priority': 7, 'description': 'System settings'},
            'file_manager': {'priority': 7, 'description': 'File manager'}
        }
        
    def simulate_service(self, service_name):
        """Simulate a running service"""
        config = self.service_configs[service_name]
        start_time = datetime.now()
        
        print(f"✅ {service_name} started (simulated)")
        
        # Service simulation loop
        heartbeat_count = 0
        while self.running and service_name in self.services:
            time.sleep(10)  # Heartbeat every 10 seconds
            heartbeat_count += 1
            
            if heartbeat_count % 6 == 0:  # Every minute
                uptime = datetime.now() - start_time
                print(f"💓 {service_name} heartbeat (uptime: {uptime})")
                
        print(f"🛑 {service_name} stopped")
        
    def start_service(self, service_name):
        """Start a service simulation"""
        if service_name in self.services:
            print(f"⚠️  {service_name} already running")
            return
            
        config = self.service_configs[service_name]
        
        # Start service thread
        thread = threading.Thread(target=self.simulate_service, args=(service_name,))
        thread.daemon = True
        thread.start()
        
        self.services[service_name] = {
            'thread': thread,
            'config': config,
            'start_time': datetime.now()
        }
        
    def stop_service(self, service_name):
        """Stop a service simulation"""
        if service_name in self.services:
            del self.services[service_name]
            print(f"🛑 {service_name} stopped")
        
    def start_all_services(self):
        """Start all services in priority order"""
        print("🚀 Starting OAOS simulation...")
        
        # Sort by priority
        sorted_services = sorted(
            self.service_configs.items(),
            key=lambda x: x[1]['priority']
        )
        
        for service_name, config in sorted_services:
            print(f"🚀 Starting {service_name}: {config['description']}")
            self.start_service(service_name)
            time.sleep(0.5)  # Small delay between starts
            
        print(f"✅ Started {len(self.services)} services in simulation mode")
        
    def stop_all_services(self):
        """Stop all services"""
        print("🛑 Stopping all services...")
        service_names = list(self.services.keys())
        for service_name in service_names:
            self.stop_service(service_name)
        print("✅ All services stopped")
        
    def show_status(self):
        """Show service status"""
        print("\n" + "="*60)
        print("🚀 OAOS SIMULATION STATUS")
        print("="*60)
        
        if not self.services:
            print("❌ No services running")
            return
            
        for service_name, service_info in self.services.items():
            config = service_info['config']
            start_time = service_info['start_time']
            uptime = datetime.now() - start_time
            
            print(f"🟢 {service_name}")
            print(f"   Description: {config['description']}")
            print(f"   Priority: {config['priority']}")
            print(f"   Uptime: {uptime}")
            print(f"   Status: RUNNING (simulated)")
            print()
            
    def run_interactive(self):
        """Run interactive simulation"""
        print("🎮 OAOS Simulation Interactive Mode")
        print("Commands: start, stop, status, quit")
        
        while True:
            try:
                cmd = input("\nOAOS-SIM> ").strip().lower()
                
                if cmd in ['quit', 'exit', 'q']:
                    break
                elif cmd == 'start':
                    self.start_all_services()
                elif cmd == 'stop':
                    self.stop_all_services()
                elif cmd == 'status':
                    self.show_status()
                elif cmd.startswith('start '):
                    service = cmd.split(' ', 1)[1]
                    if service in self.service_configs:
                        self.start_service(service)
                    else:
                        print(f"❌ Unknown service: {service}")
                elif cmd.startswith('stop '):
                    service = cmd.split(' ', 1)[1]
                    self.stop_service(service)
                elif cmd == 'help':
                    print("Available commands:")
                    print("  start - Start all services")
                    print("  stop - Stop all services")
                    print("  status - Show service status")
                    print("  start <service> - Start specific service")
                    print("  stop <service> - Stop specific service")
                    print("  quit - Exit")
                else:
                    print("❌ Unknown command. Type 'help' for available commands.")
                    
            except KeyboardInterrupt:
                break
            except EOFError:
                break
                
        self.running = False
        self.stop_all_services()
        
    def run_daemon(self):
        """Run as daemon with all services"""
        self.start_all_services()
        
        print("🎯 OAOS simulation running. Press Ctrl+C to stop.")
        try:
            while self.running:
                time.sleep(1)
        except KeyboardInterrupt:
            print("\n🛑 Shutting down simulation...")
            
        self.running = False
        self.stop_all_services()

def main():
    sim = OAOSSimulation()
    
    if len(sys.argv) > 1:
        command = sys.argv[1].lower()
        
        if command == 'start':
            sim.run_daemon()
        elif command == 'interactive':
            sim.run_interactive()
        elif command == 'status':
            sim.show_status()
        else:
            print("Usage: python run-oaos-simulation.py [start|interactive|status]")
    else:
        # Default to interactive
        sim.run_interactive()

if __name__ == "__main__":
    main()