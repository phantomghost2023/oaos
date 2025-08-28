#!/usr/bin/env python3
"""
OAOS Service Builder
Tool for creating and extending OAOS system services
"""

import tkinter as tk
from tkinter import ttk, messagebox, filedialog
import os
import json
from pathlib import Path
from datetime import datetime

class OAOSServiceBuilder:
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("OAOS Service Builder")
        self.root.geometry("900x700")
        
        self.service_templates = {
            "basic_service": {
                "name": "Basic Service",
                "description": "Simple background service with IPC support",
                "files": ["service_main.c", "service_api.h", "CMakeLists.txt"]
            },
            "ui_service": {
                "name": "UI Service", 
                "description": "Service with user interface components",
                "files": ["service_main.cpp", "ui_components.cpp", "service_api.h", "CMakeLists.txt"]
            },
            "network_service": {
                "name": "Network Service",
                "description": "Service with networking capabilities",
                "files": ["network_service.c", "network_api.h", "protocol_handler.c", "CMakeLists.txt"]
            },
            "data_service": {
                "name": "Data Service",
                "description": "Service for data processing and storage",
                "files": ["data_service.c", "database_manager.c", "data_api.h", "CMakeLists.txt"]
            },
            "hardware_service": {
                "name": "Hardware Service",
                "description": "Service for hardware interaction via HAL",
                "files": ["hardware_service.c", "hal_interface.c", "hardware_api.h", "CMakeLists.txt"]
            }
        }
        
        self.setup_ui()
        
    def setup_ui(self):
        # Main container
        main_frame = ttk.Frame(self.root)
        main_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Title
        title_label = tk.Label(main_frame, text="🔧 OAOS Service Builder", 
                              font=('Arial', 16, 'bold'))
        title_label.pack(pady=(0, 20))
        
        # Create notebook
        self.notebook = ttk.Notebook(main_frame)
        self.notebook.pack(fill=tk.BOTH, expand=True)
        
        # Create tabs
        self.create_new_service_tab()
        self.create_extend_service_tab()
        self.create_service_manager_tab()
        
    def create_new_service_tab(self):
        new_service_frame = ttk.Frame(self.notebook)
        self.notebook.add(new_service_frame, text="➕ New Service")
        
        # Service configuration
        config_frame = ttk.LabelFrame(new_service_frame, text="Service Configuration")
        config_frame.pack(fill=tk.X, padx=10, pady=10)
        
        # Service name
        ttk.Label(config_frame, text="Service Name:").grid(row=0, column=0, sticky='w', padx=5, pady=5)
        self.service_name_var = tk.StringVar()
        ttk.Entry(config_frame, textvariable=self.service_name_var, width=30).grid(row=0, column=1, padx=5, pady=5)
        
        # Service description
        ttk.Label(config_frame, text="Description:").grid(row=1, column=0, sticky='w', padx=5, pady=5)
        self.service_desc_var = tk.StringVar()
        ttk.Entry(config_frame, textvariable=self.service_desc_var, width=30).grid(row=1, column=1, padx=5, pady=5)
        
        # Service type
        ttk.Label(config_frame, text="Service Type:").grid(row=2, column=0, sticky='w', padx=5, pady=5)
        self.service_type_var = tk.StringVar(value="basic_service")
        type_combo = ttk.Combobox(config_frame, textvariable=self.service_type_var, 
                                 values=list(self.service_templates.keys()), state="readonly")
        type_combo.grid(row=2, column=1, padx=5, pady=5)
        type_combo.bind('<<ComboboxSelected>>', self.on_service_type_changed)
        
        # Priority
        ttk.Label(config_frame, text="Priority:").grid(row=3, column=0, sticky='w', padx=5, pady=5)
        self.priority_var = tk.StringVar(value="NORMAL")
        priority_combo = ttk.Combobox(config_frame, textvariable=self.priority_var,
                                    values=["CRITICAL", "HIGH", "NORMAL", "LOW"], state="readonly")
        priority_combo.grid(row=3, column=1, padx=5, pady=5)
        
        # Dependencies
        ttk.Label(config_frame, text="Dependencies:").grid(row=4, column=0, sticky='w', padx=5, pady=5)
        self.dependencies_var = tk.StringVar()
        ttk.Entry(config_frame, textvariable=self.dependencies_var, width=30).grid(row=4, column=1, padx=5, pady=5)
        ttk.Label(config_frame, text="(comma-separated)", font=('Arial', 8)).grid(row=4, column=2, sticky='w', padx=5)
        
        # Service template info
        template_frame = ttk.LabelFrame(new_service_frame, text="Template Information")
        template_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.template_info_text = tk.Text(template_frame, height=6, width=70)
        self.template_info_text.pack(padx=10, pady=10)
        
        # Features
        features_frame = ttk.LabelFrame(new_service_frame, text="Service Features")
        features_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.features_vars = {}
        features = [
            ("IPC Communication", "ipc"),
            ("Event System", "events"),
            ("Configuration Support", "config"),
            ("Logging", "logging"),
            ("Error Recovery", "recovery"),
            ("Performance Monitoring", "monitoring"),
            ("Security Integration", "security"),
            ("Database Support", "database")
        ]
        
        for i, (feature_name, feature_key) in enumerate(features):
            var = tk.BooleanVar(value=True if feature_key in ["ipc", "logging"] else False)
            self.features_vars[feature_key] = var
            ttk.Checkbutton(features_frame, text=feature_name, variable=var).grid(
                row=i//2, column=i%2, sticky='w', padx=10, pady=2)
        
        # Generate button
        ttk.Button(new_service_frame, text="Generate Service", 
                  command=self.generate_service).pack(pady=20)
        
        # Update template info
        self.on_service_type_changed()
        
    def create_extend_service_tab(self):
        extend_frame = ttk.Frame(self.notebook)
        self.notebook.add(extend_frame, text="🔧 Extend Service")
        
        # Existing services
        services_frame = ttk.LabelFrame(extend_frame, text="Existing Services")
        services_frame.pack(fill=tk.X, padx=10, pady=10)
        
        # Service list
        self.services_listbox = tk.Listbox(services_frame, height=8)
        self.services_listbox.pack(fill=tk.X, padx=10, pady=10)
        
        # Populate with existing services
        self.refresh_services_list()
        
        ttk.Button(services_frame, text="Refresh List", 
                  command=self.refresh_services_list).pack(pady=5)
        
        # Extension options
        extension_frame = ttk.LabelFrame(extend_frame, text="Extension Options")
        extension_frame.pack(fill=tk.X, padx=10, pady=10)
        
        extensions = [
            ("Add REST API", "rest_api"),
            ("Add WebSocket Support", "websocket"),
            ("Add Database Integration", "database"),
            ("Add Caching Layer", "cache"),
            ("Add Authentication", "auth"),
            ("Add Rate Limiting", "rate_limit"),
            ("Add Metrics Collection", "metrics"),
            ("Add Health Checks", "health")
        ]
        
        self.extension_vars = {}
        for i, (ext_name, ext_key) in enumerate(extensions):
            var = tk.BooleanVar()
            self.extension_vars[ext_key] = var
            ttk.Checkbutton(extension_frame, text=ext_name, variable=var).grid(
                row=i//2, column=i%2, sticky='w', padx=10, pady=2)
        
        ttk.Button(extend_frame, text="Extend Selected Service", 
                  command=self.extend_service).pack(pady=20)
        
    def create_service_manager_tab(self):
        manager_frame = ttk.Frame(self.notebook)
        self.notebook.add(manager_frame, text="📊 Service Manager")
        
        # Service status
        status_frame = ttk.LabelFrame(manager_frame, text="Service Status")
        status_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Create treeview for services
        columns = ('Name', 'Type', 'Priority', 'Status', 'Dependencies')
        self.service_tree = ttk.Treeview(status_frame, columns=columns, show='headings', height=15)
        
        for col in columns:
            self.service_tree.heading(col, text=col)
            self.service_tree.column(col, width=120)
        
        self.service_tree.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Control buttons
        control_frame = ttk.Frame(status_frame)
        control_frame.pack(fill=tk.X, padx=10, pady=5)
        
        ttk.Button(control_frame, text="Refresh Status", 
                  command=self.refresh_service_status).pack(side=tk.LEFT, padx=5)
        ttk.Button(control_frame, text="Start Service", 
                  command=self.start_selected_service).pack(side=tk.LEFT, padx=5)
        ttk.Button(control_frame, text="Stop Service", 
                  command=self.stop_selected_service).pack(side=tk.LEFT, padx=5)
        ttk.Button(control_frame, text="Restart Service", 
                  command=self.restart_selected_service).pack(side=tk.LEFT, padx=5)
        
        # Service details
        details_frame = ttk.LabelFrame(manager_frame, text="Service Details")
        details_frame.pack(fill=tk.X, padx=10, pady=10)
        
        self.service_details_text = tk.Text(details_frame, height=8)
        self.service_details_text.pack(fill=tk.X, padx=10, pady=10)
        
        # Initial refresh
        self.refresh_service_status()
        
    def on_service_type_changed(self, event=None):
        """Update template information when service type changes"""
        service_type = self.service_type_var.get()
        if service_type in self.service_templates:
            template = self.service_templates[service_type]
            
            info_text = f"""Template: {template['name']}

Description: {template['description']}

Generated Files:
"""
            for file in template['files']:
                info_text += f"  • {file}\n"
                
            info_text += f"""
This template will create a complete {template['name'].lower()} with:
- Service main entry point
- IPC communication interface
- Configuration management
- Error handling and logging
- Integration with OAOS service manager
- CMake build configuration
"""
            
            self.template_info_text.delete(1.0, tk.END)
            self.template_info_text.insert(1.0, info_text)
            
    def generate_service(self):
        """Generate a new service based on configuration"""
        service_name = self.service_name_var.get().strip()
        if not service_name:
            messagebox.showerror("Error", "Please enter a service name")
            return
            
        # Validate service name
        if not service_name.replace('_', '').isalnum():
            messagebox.showerror("Error", "Service name must contain only letters, numbers, and underscores")
            return
            
        service_desc = self.service_desc_var.get().strip()
        service_type = self.service_type_var.get()
        priority = self.priority_var.get()
        dependencies = [dep.strip() for dep in self.dependencies_var.get().split(',') if dep.strip()]
        
        # Create service directory
        service_dir = Path(f"system/{service_name}")
        service_dir.mkdir(exist_ok=True)
        
        # Create subdirectories
        (service_dir / "src").mkdir(exist_ok=True)
        (service_dir / "include" / "oaos").mkdir(parents=True, exist_ok=True)
        (service_dir / "tests").mkdir(exist_ok=True)
        
        try:
            # Generate service files based on template
            self.generate_service_files(service_dir, service_name, service_desc, service_type, priority, dependencies)
            
            # Update service registry
            self.update_service_registry(service_name, service_desc, priority, dependencies)
            
            messagebox.showinfo("Success", f"Service '{service_name}' generated successfully!\n\nLocation: {service_dir}")
            
        except Exception as e:
            messagebox.showerror("Error", f"Failed to generate service: {e}")
            
    def generate_service_files(self, service_dir, name, desc, service_type, priority, dependencies):
        """Generate service source files"""
        
        # Generate main service file
        if service_type == "basic_service":
            self.generate_basic_service_main(service_dir, name, desc, priority, dependencies)
        elif service_type == "ui_service":
            self.generate_ui_service_main(service_dir, name, desc, priority, dependencies)
        elif service_type == "network_service":
            self.generate_network_service_main(service_dir, name, desc, priority, dependencies)
        elif service_type == "data_service":
            self.generate_data_service_main(service_dir, name, desc, priority, dependencies)
        elif service_type == "hardware_service":
            self.generate_hardware_service_main(service_dir, name, desc, priority, dependencies)
            
        # Generate header file
        self.generate_service_header(service_dir, name, desc)
        
        # Generate CMakeLists.txt
        self.generate_cmake_file(service_dir, name, service_type)
        
        # Generate test file
        self.generate_test_file(service_dir, name)
        
        # Generate README
        self.generate_readme(service_dir, name, desc, service_type)
        
    def generate_basic_service_main(self, service_dir, name, desc, priority, dependencies):
        """Generate basic service main file"""
        main_content = f'''/*
 * {name.title()} Service
 * {desc}
 * Generated by OAOS Service Builder on {datetime.now().strftime("%Y-%m-%d %H:%M:%S")}
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "oaos/{name}.h"
#include "oaos/system_integration.h"
#include "oaos/logging.h"

static volatile int running = 1;
static {name}_context_t service_context;

void signal_handler(int sig) {{
    if (sig == SIGTERM || sig == SIGINT) {{
        oaos_log(LOG_INFO, "{name}", "Received shutdown signal");
        running = 0;
    }}
}}

int {name}_init({name}_context_t *ctx) {{
    if (!ctx) return -1;
    
    memset(ctx, 0, sizeof({name}_context_t));
    
    // Initialize service context
    ctx->service_id = oaos_register_service("{name}", "{desc}", {priority}_PRIORITY);
    if (ctx->service_id < 0) {{
        oaos_log(LOG_ERROR, "{name}", "Failed to register service");
        return -1;
    }}
    
    // Initialize IPC
    if (oaos_ipc_init(&ctx->ipc_context, "{name}") < 0) {{
        oaos_log(LOG_ERROR, "{name}", "Failed to initialize IPC");
        return -1;
    }}
    
    // Subscribe to system events
    oaos_event_subscribe("system.shutdown", {name}_handle_shutdown, ctx);
    oaos_event_subscribe("system.config_changed", {name}_handle_config_change, ctx);
    
    oaos_log(LOG_INFO, "{name}", "Service initialized successfully");
    return 0;
}}

void {name}_cleanup({name}_context_t *ctx) {{
    if (!ctx) return;
    
    oaos_ipc_cleanup(&ctx->ipc_context);
    oaos_unregister_service(ctx->service_id);
    
    oaos_log(LOG_INFO, "{name}", "Service cleanup completed");
}}

int {name}_process_request(const char *request, char *response, size_t response_size) {{
    if (!request || !response) return -1;
    
    // Process service-specific requests
    if (strcmp(request, "status") == 0) {{
        snprintf(response, response_size, "{{\\\"status\\\": \\\"running\\\", \\\"service\\\": \\\"{name}\\\"}}");\n        return 0;
    }}
    
    if (strcmp(request, "info") == 0) {{
        snprintf(response, response_size, "{{\\\"name\\\": \\\"{name}\\\", \\\"description\\\": \\\"{desc}\\\"}}");\n        return 0;
    }}
    
    // Unknown request
    snprintf(response, response_size, "{{\\\"error\\\": \\\"unknown_request\\\"}}");\n    return -1;
}}

void {name}_handle_shutdown(const char *event, const void *data, void *user_data) {{
    oaos_log(LOG_INFO, "{name}", "Handling system shutdown");
    running = 0;
}}

void {name}_handle_config_change(const char *event, const void *data, void *user_data) {{
    oaos_log(LOG_INFO, "{name}", "Configuration changed, reloading...");
    // Reload configuration here
}}

int main(int argc, char *argv[]) {{
    // Setup signal handlers
    signal(SIGTERM, signal_handler);
    signal(SIGINT, signal_handler);
    
    // Initialize logging
    oaos_log_init("{name}");
    oaos_log(LOG_INFO, "{name}", "Starting {name} service");
    
    // Initialize service
    if ({name}_init(&service_context) < 0) {{
        oaos_log(LOG_ERROR, "{name}", "Failed to initialize service");
        return 1;
    }}
    
    // Main service loop
    while (running) {{
        // Handle IPC messages
        char request[1024];
        char response[1024];
        
        if (oaos_ipc_receive(&service_context.ipc_context, request, sizeof(request)) > 0) {{
            if ({name}_process_request(request, response, sizeof(response)) == 0) {{
                oaos_ipc_send(&service_context.ipc_context, response);
            }}
        }}
        
        // Service-specific processing
        // Add your service logic here
        
        // Small delay to prevent busy waiting
        usleep(10000); // 10ms
    }}
    
    // Cleanup
    {name}_cleanup(&service_context);
    oaos_log(LOG_INFO, "{name}", "Service stopped");
    
    return 0;
}}
'''
        
        with open(service_dir / "src" / f"{name}_main.c", 'w') as f:
            f.write(main_content)
            
    def generate_service_header(self, service_dir, name, desc):
        """Generate service header file"""
        header_content = f'''/*
 * {name.title()} Service API
 * {desc}
 * Generated by OAOS Service Builder
 */

#ifndef OAOS_{name.upper()}_H
#define OAOS_{name.upper()}_H

#include <stdint.h>
#include <stddef.h>
#include "oaos/ipc_framework.h"

#ifdef __cplusplus
extern "C" {{
#endif

// Service context structure
typedef struct {{
    int service_id;
    oaos_ipc_context_t ipc_context;
    // Add service-specific fields here
}} {name}_context_t;

// Service API functions
int {name}_init({name}_context_t *ctx);
void {name}_cleanup({name}_context_t *ctx);
int {name}_process_request(const char *request, char *response, size_t response_size);

// Event handlers
void {name}_handle_shutdown(const char *event, const void *data, void *user_data);
void {name}_handle_config_change(const char *event, const void *data, void *user_data);

// Service-specific functions
// Add your API functions here

#ifdef __cplusplus
}}
#endif

#endif // OAOS_{name.upper()}_H
'''
        
        with open(service_dir / "include" / "oaos" / f"{name}.h", 'w') as f:
            f.write(header_content)
            
    def generate_cmake_file(self, service_dir, name, service_type):
        """Generate CMakeLists.txt file"""
        cmake_content = f'''cmake_minimum_required(VERSION 3.16)
project({name}_service)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Include directories
include_directories(${{CMAKE_SOURCE_DIR}}/system/include)
include_directories(${{CMAKE_SOURCE_DIR}}/include)
include_directories(include)

# Source files
set(SOURCES
    src/{name}_main.c
)

# Create executable
add_executable({name}_service ${{SOURCES}})

# Link libraries
target_link_libraries({name}_service
    oaos_system_integration
    oaos_ipc
    oaos_logging
    pthread
)

# Install
install(TARGETS {name}_service
    RUNTIME DESTINATION bin
)

# Tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
'''
        
        with open(service_dir / "CMakeLists.txt", 'w') as f:
            f.write(cmake_content)
            
    def generate_test_file(self, service_dir, name):
        """Generate test file"""
        test_content = f'''/*
 * {name.title()} Service Tests
 * Generated by OAOS Service Builder
 */

#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "oaos/{name}.h"

void test_{name}_init() {{
    {name}_context_t ctx;
    
    // Test initialization
    int result = {name}_init(&ctx);
    assert(result == 0);
    
    // Cleanup
    {name}_cleanup(&ctx);
    
    printf("test_{name}_init: PASSED\\n");
}}

void test_{name}_process_request() {{
    char response[1024];
    
    // Test status request
    int result = {name}_process_request("status", response, sizeof(response));
    assert(result == 0);
    assert(strstr(response, "running") != NULL);
    
    // Test info request
    result = {name}_process_request("info", response, sizeof(response));
    assert(result == 0);
    assert(strstr(response, "{name}") != NULL);
    
    // Test unknown request
    result = {name}_process_request("unknown", response, sizeof(response));
    assert(result == -1);
    assert(strstr(response, "error") != NULL);
    
    printf("test_{name}_process_request: PASSED\\n");
}}

int main() {{
    printf("Running {name} service tests...\\n");
    
    test_{name}_init();
    test_{name}_process_request();
    
    printf("All tests passed!\\n");
    return 0;
}}
'''
        
        test_dir = service_dir / "tests"
        with open(test_dir / f"test_{name}.c", 'w') as f:
            f.write(test_content)
            
        # Test CMakeLists.txt
        test_cmake = f'''add_executable(test_{name} test_{name}.c)
target_link_libraries(test_{name} {name}_service_lib)
add_test(NAME {name}_test COMMAND test_{name})
'''
        
        with open(test_dir / "CMakeLists.txt", 'w') as f:
            f.write(test_cmake)
            
    def generate_readme(self, service_dir, name, desc, service_type):
        """Generate README file"""
        readme_content = f'''# {name.title()} Service

{desc}

## Overview

This service was generated using the OAOS Service Builder. It provides a {service_type.replace('_', ' ')} implementation with full integration into the OAOS ecosystem.

## Features

- IPC communication support
- Event system integration
- Configuration management
- Error handling and logging
- Service lifecycle management
- Health monitoring

## Building

```bash
mkdir build && cd build
cmake ..
make
```

## Running

```bash
./{name}_service
```

## Testing

```bash
make test
```

## API

The service provides the following IPC endpoints:

- `status` - Get service status
- `info` - Get service information

## Configuration

Service configuration is managed through the OAOS configuration system.

## Integration

This service integrates with:
- OAOS System Integration Manager
- IPC Framework
- Event System
- Logging System

## Development

To extend this service:

1. Add new functions to `include/oaos/{name}.h`
2. Implement functions in `src/{name}_main.c`
3. Add tests in `tests/test_{name}.c`
4. Update this README

Generated on: {datetime.now().strftime("%Y-%m-%d %H:%M:%S")}
'''
        
        with open(service_dir / "README.md", 'w') as f:
            f.write(readme_content)
            
    def update_service_registry(self, name, desc, priority, dependencies):
        """Update the service registry with new service"""
        registry_file = Path("system/services/service_registry.json")
        
        # Load existing registry or create new
        if registry_file.exists():
            with open(registry_file, 'r') as f:
                registry = json.load(f)
        else:
            registry = {"services": {}}
            
        # Add new service
        registry["services"][name] = {
            "name": name,
            "description": desc,
            "priority": priority,
            "dependencies": dependencies,
            "binary": f"system/{name}/{name}_service",
            "type": "generated",
            "created": datetime.now().isoformat()
        }
        
        # Save registry
        registry_file.parent.mkdir(exist_ok=True)
        with open(registry_file, 'w') as f:
            json.dump(registry, f, indent=2)
            
    def refresh_services_list(self):
        """Refresh the list of existing services"""
        self.services_listbox.delete(0, tk.END)
        
        # Scan system directory for services
        system_dir = Path("system")
        if system_dir.exists():
            for service_dir in system_dir.iterdir():
                if service_dir.is_dir() and service_dir.name not in ["include", "services"]:
                    self.services_listbox.insert(tk.END, service_dir.name)
                    
    def extend_service(self):
        """Extend selected service with additional features"""
        selection = self.services_listbox.curselection()
        if not selection:
            messagebox.showerror("Error", "Please select a service to extend")
            return
            
        service_name = self.services_listbox.get(selection[0])
        
        # Get selected extensions
        selected_extensions = []
        for ext_key, var in self.extension_vars.items():
            if var.get():
                selected_extensions.append(ext_key)
                
        if not selected_extensions:
            messagebox.showwarning("Warning", "No extensions selected")
            return
            
        try:
            self.apply_extensions(service_name, selected_extensions)
            messagebox.showinfo("Success", f"Extensions applied to {service_name}")
        except Exception as e:
            messagebox.showerror("Error", f"Failed to extend service: {e}")
            
    def apply_extensions(self, service_name, extensions):
        """Apply selected extensions to service"""
        service_dir = Path(f"system/{service_name}")
        
        for extension in extensions:
            if extension == "rest_api":
                self.add_rest_api_extension(service_dir, service_name)
            elif extension == "database":
                self.add_database_extension(service_dir, service_name)
            elif extension == "metrics":
                self.add_metrics_extension(service_dir, service_name)
            # Add more extensions as needed
            
    def add_rest_api_extension(self, service_dir, service_name):
        """Add REST API extension"""
        api_content = f'''/*
 * REST API Extension for {service_name}
 * Generated by OAOS Service Builder
 */

#include <microhttpd.h>
#include "oaos/{service_name}.h"

static struct MHD_Daemon *api_daemon = NULL;

static int api_handler(void *cls, struct MHD_Connection *connection,
                      const char *url, const char *method,
                      const char *version, const char *upload_data,
                      size_t *upload_data_size, void **con_cls) {{
    
    const char *response_data = "{{\\\"service\\\": \\\"{service_name}\\\", \\\"status\\\": \\\"ok\\\"}}";
    struct MHD_Response *response;
    int ret;
    
    response = MHD_create_response_from_buffer(strlen(response_data),
                                             (void*)response_data,
                                             MHD_RESPMEM_PERSISTENT);
    
    MHD_add_response_header(response, "Content-Type", "application/json");
    ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
    MHD_destroy_response(response);
    
    return ret;
}}

int {service_name}_start_api(int port) {{
    api_daemon = MHD_start_daemon(MHD_USE_SELECT_INTERNALLY, port, NULL, NULL,
                                 &api_handler, NULL, MHD_OPTION_END);
    
    return api_daemon ? 0 : -1;
}}

void {service_name}_stop_api() {{
    if (api_daemon) {{
        MHD_stop_daemon(api_daemon);
        api_daemon = NULL;
    }}
}}
'''
        
        with open(service_dir / "src" / f"{service_name}_api.c", 'w') as f:
            f.write(api_content)
            
    def refresh_service_status(self):
        """Refresh service status in the tree view"""
        # Clear existing items
        for item in self.service_tree.get_children():
            self.service_tree.delete(item)
            
        # Load service registry
        registry_file = Path("system/services/service_registry.json")
        if registry_file.exists():
            with open(registry_file, 'r') as f:
                registry = json.load(f)
                
            for service_name, service_info in registry.get("services", {}).items():
                # Mock status for now - in real implementation, check actual service status
                status = "Running" if service_name in ["init", "hal"] else "Stopped"
                
                self.service_tree.insert('', 'end', values=(
                    service_name,
                    service_info.get("type", "unknown"),
                    service_info.get("priority", "NORMAL"),
                    status,
                    ", ".join(service_info.get("dependencies", []))
                ))
                
    def start_selected_service(self):
        """Start selected service"""
        selection = self.service_tree.selection()
        if not selection:
            messagebox.showwarning("Warning", "Please select a service")
            return
            
        item = self.service_tree.item(selection[0])
        service_name = item['values'][0]
        
        messagebox.showinfo("Info", f"Starting service: {service_name}")
        # In real implementation, actually start the service
        
    def stop_selected_service(self):
        """Stop selected service"""
        selection = self.service_tree.selection()
        if not selection:
            messagebox.showwarning("Warning", "Please select a service")
            return
            
        item = self.service_tree.item(selection[0])
        service_name = item['values'][0]
        
        messagebox.showinfo("Info", f"Stopping service: {service_name}")
        # In real implementation, actually stop the service
        
    def restart_selected_service(self):
        """Restart selected service"""
        selection = self.service_tree.selection()
        if not selection:
            messagebox.showwarning("Warning", "Please select a service")
            return
            
        item = self.service_tree.item(selection[0])
        service_name = item['values'][0]
        
        messagebox.showinfo("Info", f"Restarting service: {service_name}")
        # In real implementation, actually restart the service
        
    def run(self):
        self.root.mainloop()

if __name__ == "__main__":
    builder = OAOSServiceBuilder()
    builder.run()