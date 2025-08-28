#!/usr/bin/env python3
"""
OAOS Service Deployment Manager
Manages the startup, monitoring, and shutdown of all OAOS services
"""

import os
import sys
import subprocess
import time
import json
import signal
import threading
from pathlib import Path
from datetime import datetime
import psutil

class OAOSServiceManager:
    def __init__(self):
        self.project_root = Path.cwd()
        self.build_dir = self.project_root / "build"
        self.install_dir = self.project_root / "install"
        self.services = {}
        self.running = True
        
        # Service definitions with dependencies
        self.service_definitions = {
            'init': {
                'binary': 'system/init/init_main',
                'priority': 1,
                'dependencies': [],
                'args': ['--daemon'],
                'description': 'System initialization service'
            },
            'hal': {
                'binary': 'system/hal/hal_core',
                'priority': 2,
                'dependencies': ['init'],
                'args': ['--daemon'],
                'description': 'Hardware Abstraction Layer'
            },
            'privacy_manager': {
                'binary': 'system/services/privacy_manager',
                'priority': 3,
                'dependencies': ['init', 'hal'],
                'args': ['--daemon'],
                'description': 'Privacy management service'
            },
            'security_manager': {
                'binary': 'system/services/security_manager',
                'priority': 3,
                'dependencies': ['init', 'hal'],
                'args': ['--daemon'],
                'description': 'Security management service'
            },
            'system_integration_manager': {
                'binary': 'system/services/system_integration_manager',
                'priority': 4,
                'dependencies': ['init', 'hal', 'privacy_manager', 'security_manager'],
                'args': ['--daemon'],
                'description': 'System integration and IPC manager'
            },
            'package_manager': {
                'binary': 'system/package_manager/package_manager_core',
                'priority': 5,
                'dependencies': ['system_integration_manager'],
                'args': ['--daemon'],
                'description': 'Package management service'
            },
            'update_manager': {
                'binary': 'system/services/update_manager',
                'priority': 5,
                'dependencies': ['system_integration_manager'],
                'args': ['--daemon'],
                'description': 'System update service'
            },
            'ui_framework': {
                'binary': 'system/ui_framework/ui_demo',
                'priority': 6,
                'dependencies': ['system_integration_manager'],
                'args': ['--daemon'],
                'description': 'UI framework service'
            },
            'launcher': {
                'binary': 'system/launcher/launcher_main',
                'priority': 7,
                'dependencies': ['ui_framework'],
                'args': ['--daemon'],
                'description': 'System launcher'
            },
            'settings': {
                'binary': 'system/settings/settings_main',
                'priority': 7,
                'dependencies': ['ui_framework'],
                'args': ['--daemon'],
                'description': 'System settings application'
            },
            'file_manager': {
                'binary': 'system/file_manager/file_manager_main',
                'priority': 7,
                'dependencies': ['ui_framework'],
                'args': ['--daemon'],
                'description': 'File manager application'
            }
        }
        
    def check_build_status(self):
        """Check if OAOS has been built"""
        if not self.build_dir.exists():
            print("❌ Build directory not found. Please build OAOS first.")
            print("Run: wsl ./build-oaos.sh")
            return False
            
        # Check for key binaries
        missing_binaries = []
        for service_name, config in self.service_definitions.items():
            binary_path = self.build_dir / config['binary']
            if not binary_path.exists():
                missing_binaries.append(f"{service_name}: {binary_path}")
                
        if missing_binaries:
            print("❌ Missing service binaries:")
            for binary in missing_binaries:
                print(f"   {binary}")
            print("\nBuilding missing components...")
            return self.build_missing_components()
            
        return True
        
    def build_missing_components(self):
        """Build missing OAOS components"""
        print("🔨 Building OAOS components...")
        
        try:
            # Check if we're in WSL or native Linux
            if os.path.exists('/proc/version'):
                with open('/proc/version', 'r') as f:
                    if 'Microsoft' in f.read():
                        print("🐧 Detected WSL environment")
                    else:
                        print("🐧 Detected native Linux environment")
            else:
                print("🪟 Detected Windows environment - using simulation mode")
                return self.setup_simulation_mode()
                
            # Create build directory
            self.build_dir.mkdir(exist_ok=True)
            os.chdir(self.build_dir)
            
            # Configure and build
            subprocess.run(['cmake', '..', '-DCMAKE_BUILD_TYPE=Release'], check=True)
            subprocess.run(['make', '-j4'], check=True)
            
            print("✅ Build completed successfully!")
            return True
            
        except subprocess.CalledProcessError as e:
            print(f"❌ Build failed: {e}")
            print("Falling back to simulation mode...")
            return self.setup_simulation_mode()
        except Exception as e:
            print(f"❌ Build error: {e}")
            print("Falling back to simulation mode...")
            return self.setup_simulation_mode()
            
    def setup_simulation_mode(self):
        """Set up simulation mode for testing without real binaries"""
        print("🎭 Setting up simulation mode...")
        
        # Create mock binaries
        mock_dir = self.project_root / "mock_services"
        mock_dir.mkdir(exist_ok=True)
        
        mock_service_script = '''#!/bin/bash
SERVICE_NAME="$1"
echo "Mock service $SERVICE_NAME started (PID: $$)"
echo "Service $SERVICE_NAME running in simulation mode"

# Create PID file
mkdir -p /tmp/oaos
echo $$ > "/tmp/oaos/$SERVICE_NAME.pid"

# Simulate service activity
while true; do
    echo "$(date): $SERVICE_NAME heartbeat"
    sleep 30
done
'''
        
        for service_name in self.service_definitions.keys():
            mock_binary = mock_dir / f"{service_name}_mock"
            with open(mock_binary, 'w', encoding='utf-8') as f:
                f.write(mock_service_script)
            os.chmod(mock_binary, 0o755)
            
        print("✅ Simulation mode ready!")
        return True
        
    def start_service(self, service_name):
        """Start a single service"""
        if service_name in self.services:
            print(f"⚠️  Service {service_name} already running")
            return True
            
        config = self.service_definitions[service_name]
        
        # Check dependencies
        for dep in config['dependencies']:
            if dep not in self.services:
                print(f"🔗 Starting dependency: {dep}")
                if not self.start_service(dep):
                    print(f"❌ Failed to start dependency {dep}")
                    return False
                    
        # Determine binary path
        binary_path = self.build_dir / config['binary']
        if not binary_path.exists():
            # Use mock service
            binary_path = self.project_root / "mock_services" / f"{service_name}_mock"
            if not binary_path.exists():
                print(f"❌ No binary or mock found for {service_name}")
                return False
                
        print(f"🚀 Starting {service_name}: {config['description']}")
        
        try:
            # Start the service
            args = [str(binary_path)] + config['args'] + [service_name]
            process = subprocess.Popen(
                args,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                preexec_fn=os.setsid if hasattr(os, 'setsid') else None
            )
            
            # Give it a moment to start
            time.sleep(1)
            
            # Check if it's still running
            if process.poll() is None:
                self.services[service_name] = {
                    'process': process,
                    'config': config,
                    'start_time': datetime.now(),
                    'binary_path': binary_path
                }
                print(f"✅ {service_name} started (PID: {process.pid})")
                return True
            else:
                stdout, stderr = process.communicate()
                print(f"❌ {service_name} failed to start")
                if stderr:
                    print(f"Error: {stderr.decode()}")
                return False
                
        except Exception as e:
            print(f"❌ Failed to start {service_name}: {e}")
            return False
            
    def stop_service(self, service_name):
        """Stop a single service"""
        if service_name not in self.services:
            print(f"⚠️  Service {service_name} not running")
            return
            
        service_info = self.services[service_name]
        process = service_info['process']
        
        print(f"🛑 Stopping {service_name}...")
        
        try:
            # Try graceful shutdown first
            if hasattr(os, 'killpg'):
                os.killpg(os.getpgid(process.pid), signal.SIGTERM)
            else:
                process.terminate()
                
            # Wait for graceful shutdown
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                # Force kill if needed
                if hasattr(os, 'killpg'):
                    os.killpg(os.getpgid(process.pid), signal.SIGKILL)
                else:
                    process.kill()
                process.wait()
                    
            del self.services[service_name]
            print(f"✅ {service_name} stopped")
            
        except Exception as e:
            print(f"❌ Error stopping {service_name}: {e}")
            
    def start_all_services(self):
        """Start all services in dependency order"""
        print("🚀 Starting all OAOS services...")
        
        # Sort services by priority
        sorted_services = sorted(
            self.service_definitions.items(),
            key=lambda x: x[1]['priority']
        )
        
        for service_name, config in sorted_services:
            if not self.start_service(service_name):
                print(f"❌ Failed to start {service_name}, continuing...")
                
        print(f"✅ Started {len(self.services)} services")
        
    def stop_all_services(self):
        """Stop all services in reverse dependency order"""
        print("🛑 Stopping all OAOS services...")
        
        # Stop in reverse priority order
        sorted_services = sorted(
            self.services.keys(),
            key=lambda x: self.service_definitions[x]['priority'],
            reverse=True
        )
        
        for service_name in sorted_services:
            self.stop_service(service_name)
            
        print("✅ All services stopped")
        
    def monitor_services(self):
        """Monitor running services"""
        while self.running:
            try:
                # Check service health
                dead_services = []
                for service_name, service_info in self.services.items():
                    process = service_info['process']
                    if process.poll() is not None:
                        print(f"💀 Service {service_name} died unexpectedly")
                        dead_services.append(service_name)
                        
                # Remove dead services
                for service_name in dead_services:
                    del self.services[service_name]
                    
                # Restart critical services
                for service_name in dead_services:
                    config = self.service_definitions[service_name]
                    if config['priority'] <= 4:  # Critical services
                        print(f"🔄 Restarting critical service: {service_name}")
                        self.start_service(service_name)
                        
                time.sleep(10)  # Check every 10 seconds
                
            except KeyboardInterrupt:
                break
            except Exception as e:
                print(f"❌ Monitor error: {e}")
                time.sleep(5)
                
    def show_status(self):
        """Show status of all services"""
        print("\n" + "="*60)
        print("🚀 OAOS SERVICE STATUS")
        print("="*60)
        
        if not self.services:
            print("❌ No services running")
            return
            
        for service_name, service_info in self.services.items():
            process = service_info['process']
            config = service_info['config']
            start_time = service_info['start_time']
            uptime = datetime.now() - start_time
            
            status = "🟢 RUNNING" if process.poll() is None else "🔴 DEAD"
            
            print(f"Service: {service_name}")
            print(f"  Status: {status}")
            print(f"  PID: {process.pid}")
            print(f"  Priority: {config['priority']}")
            print(f"  Uptime: {uptime}")
            print(f"  Description: {config['description']}")
            print()
            
    def run_interactive(self):
        """Run interactive service manager"""
        print("🎮 OAOS Interactive Service Manager")
        print("Commands: start, stop, restart, status, quit")
        
        while True:
            try:
                cmd = input("\nOAOS> ").strip().lower()
                
                if cmd == 'quit' or cmd == 'exit':
                    break
                elif cmd == 'start':
                    self.start_all_services()
                elif cmd == 'stop':
                    self.stop_all_services()
                elif cmd == 'restart':
                    self.stop_all_services()
                    time.sleep(2)
                    self.start_all_services()
                elif cmd == 'status':
                    self.show_status()
                elif cmd.startswith('start '):
                    service = cmd.split(' ', 1)[1]
                    if service in self.service_definitions:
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
                    print("  restart - Restart all services")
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
                
        self.stop_all_services()
        
def main():
    manager = OAOSServiceManager()
    
    # Handle Ctrl+C gracefully
    def signal_handler(sig, frame):
        print("\n🛑 Shutting down OAOS services...")
        manager.running = False
        manager.stop_all_services()
        sys.exit(0)
        
    signal.signal(signal.SIGINT, signal_handler)
    
    if len(sys.argv) > 1:
        command = sys.argv[1].lower()
        
        if command == 'start':
            if not manager.check_build_status():
                sys.exit(1)
            manager.start_all_services()
            
            # Start monitoring in background
            monitor_thread = threading.Thread(target=manager.monitor_services)
            monitor_thread.daemon = True
            monitor_thread.start()
            
            print("🎯 Services started. Press Ctrl+C to stop.")
            try:
                while manager.running:
                    time.sleep(1)
            except KeyboardInterrupt:
                pass
                
        elif command == 'stop':
            manager.stop_all_services()
        elif command == 'status':
            manager.show_status()
        elif command == 'interactive':
            if not manager.check_build_status():
                sys.exit(1)
            manager.run_interactive()
        else:
            print("Usage: python deploy-oaos-services.py [start|stop|status|interactive]")
    else:
        # Default to interactive mode
        if not manager.check_build_status():
            sys.exit(1)
        manager.run_interactive()

if __name__ == "__main__":
    main()