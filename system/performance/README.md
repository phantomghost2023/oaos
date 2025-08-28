# OAOS Performance Optimization System

A comprehensive performance optimization framework for the Open Android OS, providing memory management, battery optimization, process scheduling, and system resource monitoring with intelligent alerting.

## Overview

The OAOS Performance System provides automated optimization of system resources to ensure optimal performance, battery life, and user experience. It includes intelligent algorithms for memory management, battery optimization, background process management, and real-time system monitoring.

### Key Features

- **Memory Optimization**: Intelligent garbage collection, memory compression, and app hibernation
- **Battery Optimization**: Adaptive power management with multiple optimization levels
- **Process Management**: Smart background process scheduling and priority management
- **Resource Monitoring**: Real-time system metrics collection and alerting
- **Thermal Management**: CPU and battery thermal throttling protection
- **Performance Profiling**: Detailed performance analysis and reporting

## Architecture

### Core Components

1. **PerformanceManager**: Central coordinator for all optimization activities
2. **MemoryOptimizer**: Advanced memory management and optimization
3. **BatteryOptimizer**: Intelligent battery life optimization
4. **ProcessScheduler**: Background process management and scheduling
5. **ResourceMonitor**: Real-time system monitoring and alerting
6. **ThermalManager**: Temperature-based performance throttling

### Optimization Levels

The system supports four optimization levels:

- **PERFORMANCE**: Maximum performance, higher power usage
- **BALANCED**: Optimal balance between performance and battery life
- **BATTERY_SAVER**: Maximum battery life, reduced performance
- **CUSTOM**: User-defined optimization settings

## Usage

### Command-Line Tools

#### oaos-resource-monitor
Real-time system resource monitoring with alerts.

```bash
# Basic monitoring
oaos-resource-monitor

# Monitor with 10-second intervals and alerts
oaos-resource-monitor --interval 10 --alerts

# Show top resource consumers
oaos-resource-monitor --processes --cpu --memory --battery

# Save monitoring data to file
oaos-resource-monitor --output system_metrics.csv
```

#### oaos-memory-optimizer
Memory optimization and management tool.

```bash
# Force garbage collection
oaos-memory-optimizer --gc

# Clear system caches
oaos-memory-optimizer --clear-caches

# Enable memory compression
oaos-memory-optimizer --compress

# Hibernate inactive apps
oaos-memory-optimizer --hibernate-apps

# Show memory statistics
oaos-memory-optimizer --stats
```

#### oaos-battery-optimizer
Battery life optimization tool.

```bash
# Enable battery saver mode
oaos-battery-optimizer --battery-saver

# Enable balanced optimization
oaos-battery-optimizer --balanced

# Disable power saving
oaos-battery-optimizer --performance

# Show battery statistics
oaos-battery-optimizer --stats

# Show top battery consumers
oaos-battery-optimizer --top-consumers
```

#### oaos-process-manager
Background process management tool.

```bash
# List all processes
oaos-process-manager --list

# List background processes
oaos-process-manager --background

# Limit background processes
oaos-process-manager --limit 5

# Kill process by PID
oaos-process-manager --kill 1234

# Set process priority
oaos-process-manager --priority 1234 10
```

### Programmatic API

```cpp
#include <oaos/performance.h>

using namespace oaos::performance;

// Initialize performance manager
PerformanceManager manager;
manager.initialize();

// Set optimization level
manager.setOptimizationLevel(OptimizationLevel::BALANCED);

// Start metrics collection
auto metrics_callback = [](const SystemMetrics& metrics) {
    std::cout << "CPU: " << metrics.cpu_usage_percent << "%" << std::endl;
    std::cout << "Memory: " << metrics.used_memory_mb << "MB" << std::endl;
    std::cout << "Battery: " << metrics.battery_level_percent << "%" << std::endl;
};

manager.startMetricsCollection(metrics_callback, std::chrono::seconds(5));

// Enable resource monitoring with alerts
auto alert_callback = [](const std::string& type, const std::string& message, const std::string& severity) {
    std::cout << "[" << severity << "] " << type << ": " << message << std::endl;
};

manager.startResourceMonitoring(alert_callback);

// Optimize memory
manager.optimizeMemory();

// Optimize battery
manager.optimizeBattery();

// Generate performance report
std::string report = manager.generatePerformanceReport();
std::cout << report << std::endl;
```

## Memory Optimization

### Features

- **Intelligent Garbage Collection**: Adaptive GC scheduling based on memory pressure
- **Memory Compression**: zRAM integration for efficient memory usage
- **App Hibernation**: Automatic hibernation of inactive applications
- **Cache Management**: Smart system cache clearing and optimization
- **Memory Reclaim**: Aggressive memory reclamation during low memory conditions

### Configuration

```cpp
MemoryOptimizationConfig config;
config.enable_aggressive_gc = false;
config.enable_memory_compression = true;
config.enable_swap_optimization = true;
config.low_memory_threshold_percent = 10.0;
config.critical_memory_threshold_percent = 5.0;
config.gc_frequency_seconds = 30;
config.enable_app_hibernation = true;
config.hibernation_timeout_minutes = 30;
```

### Memory Management Utilities

```cpp
// Check memory status
uint64_t total = MemoryManager::getTotalMemory();
uint64_t available = MemoryManager::getAvailableMemory();
double usage = MemoryManager::getMemoryUsagePercent();

if (MemoryManager::isLowMemory()) {
    // Trigger memory optimization
    MemoryManager::reclaimMemory(512); // Reclaim 512MB
}

// Get top memory consumers
auto top_consumers = MemoryManager::getTopMemoryConsumers(10);
for (const auto& process : top_consumers) {
    std::cout << process.name << ": " << process.memory_usage_mb << "MB" << std::endl;
}
```

## Battery Optimization

### Features

- **Adaptive CPU Throttling**: Dynamic CPU frequency scaling based on battery level
- **Background App Management**: Intelligent background process limiting
- **Display Optimization**: Adaptive brightness and power-efficient display settings
- **Network Optimization**: Reduced network polling and power-efficient networking
- **Doze Mode Integration**: Android Doze mode for deep sleep optimization
- **Thermal Protection**: Temperature-based performance throttling

### Configuration

```cpp
BatteryOptimizationConfig config;
config.enable_cpu_throttling = true;
config.enable_background_app_limits = true;
config.enable_display_optimization = true;
config.enable_network_optimization = true;
config.cpu_throttle_threshold_percent = 20.0;
config.background_app_limit = 5;
config.display_brightness_limit_percent = 80;
config.enable_adaptive_brightness = true;
config.enable_doze_mode = true;
```

### Battery Management Utilities

```cpp
// Check battery status
double level = BatteryManager::getBatteryLevel();
bool charging = BatteryManager::isCharging();
auto estimated_life = BatteryManager::getEstimatedBatteryLife();

std::cout << "Battery: " << level << "%" << std::endl;
std::cout << "Charging: " << (charging ? "Yes" : "No") << std::endl;
std::cout << "Estimated life: " << estimated_life.count() / 3600 << " hours" << std::endl;

// Get top battery consumers
auto top_consumers = BatteryManager::getTopBatteryConsumers(10);
for (const auto& process : top_consumers) {
    std::cout << process.name << ": High battery usage" << std::endl;
}

// Enable power saving
BatteryManager::enablePowerSaving(true);
```

## Process Management

### Features

- **Priority-Based Scheduling**: Intelligent process priority management
- **Background Process Limiting**: Automatic background process management
- **Thermal Throttling**: Temperature-based process throttling
- **Process Hibernation**: Suspend/resume inactive processes
- **Resource-Based Scheduling**: CPU and memory usage-based scheduling

### Configuration

```cpp
ProcessSchedulingConfig config;
config.enable_priority_scheduling = true;
config.enable_background_limits = true;
config.enable_thermal_throttling = true;
config.max_background_processes = 10;
config.foreground_process_priority = 0;
config.background_process_priority = 10;
config.system_process_priority = -10;
config.thermal_throttle_temperature = 70.0;
```

### Process Management Utilities

```cpp
// Get process information
auto all_processes = ProcessManager::getAllProcesses();
auto background_processes = ProcessManager::getBackgroundProcesses();
auto foreground_processes = ProcessManager::getForegroundProcesses();

// Process control
ProcessManager::killProcess(1234);
ProcessManager::setProcessPriority(1234, 10);

// Get top CPU consumers
auto top_cpu = ProcessManager::getTopCPUConsumers(10);
for (const auto& process : top_cpu) {
    std::cout << process.name << ": " << process.cpu_usage_percent << "%" << std::endl;
}
```

## Resource Monitoring

### Features

- **Real-Time Metrics**: Continuous system metrics collection
- **Intelligent Alerting**: Configurable alerts for resource thresholds
- **Performance Profiling**: Detailed performance analysis and reporting
- **Historical Data**: Performance trend analysis and reporting
- **Custom Metrics**: Extensible metrics collection framework

### Metrics Collection

```cpp
// Start metrics collection
auto callback = [](const SystemMetrics& metrics) {
    // Process metrics
    std::cout << "CPU: " << metrics.cpu_usage_percent << "%" << std::endl;
    std::cout << "Memory: " << metrics.used_memory_mb << "MB" << std::endl;
    std::cout << "Battery: " << metrics.battery_level_percent << "%" << std::endl;
};

manager.startMetricsCollection(callback, std::chrono::seconds(5));
```

### Alert Configuration

```cpp
AlertConfig config;
config.enable_memory_alerts = true;
config.enable_battery_alerts = true;
config.enable_thermal_alerts = true;
config.enable_performance_alerts = true;
config.memory_alert_threshold_percent = 15.0;
config.battery_alert_threshold_percent = 15.0;
config.thermal_alert_threshold_celsius = 65.0;
config.cpu_alert_threshold_percent = 90.0;

manager.setAlertConfiguration(config);
```

## Performance Profiling

### Features

- **Detailed Performance Analysis**: Comprehensive system performance profiling
- **Resource Usage Tracking**: Track CPU, memory, network, and storage usage
- **Performance Bottleneck Detection**: Identify performance bottlenecks
- **Optimization Recommendations**: Automated optimization suggestions
- **Report Generation**: Detailed performance reports in multiple formats

### Usage

```cpp
// Start profiling
manager.startProfiling("performance_profile.json");

// Run your application or workload
std::this_thread::sleep_for(std::chrono::minutes(5));

// Stop profiling and generate report
manager.stopProfiling();

// Generate performance report
std::string report = manager.generatePerformanceReport();
std::cout << report << std::endl;
```

## System Integration

### Service Integration

The performance system integrates with other OAOS services:

- **Privacy Manager**: Respects privacy settings for data collection
- **Security Manager**: Ensures secure resource access and monitoring
- **HAL**: Direct hardware access for temperature and power management
- **Package Manager**: Application lifecycle management integration

### Automatic Optimization

```cpp
// Enable automatic optimization
manager.setOptimizationLevel(OptimizationLevel::BALANCED);

// The system will automatically:
// - Adjust CPU frequency based on load and battery level
// - Manage background processes based on resource usage
// - Optimize memory usage through GC and hibernation
// - Throttle performance during thermal events
// - Alert users to resource issues
```

## Configuration Files

### System Configuration

Performance settings can be configured through JSON files:

```json
{
  "optimization_level": "balanced",
  "memory_optimization": {
    "enable_aggressive_gc": false,
    "enable_memory_compression": true,
    "low_memory_threshold_percent": 10.0,
    "gc_frequency_seconds": 30
  },
  "battery_optimization": {
    "enable_cpu_throttling": true,
    "enable_background_app_limits": true,
    "cpu_throttle_threshold_percent": 20.0,
    "background_app_limit": 5
  },
  "process_scheduling": {
    "enable_priority_scheduling": true,
    "max_background_processes": 10,
    "thermal_throttle_temperature": 70.0
  },
  "alerts": {
    "enable_memory_alerts": true,
    "enable_battery_alerts": true,
    "memory_alert_threshold_percent": 15.0,
    "battery_alert_threshold_percent": 15.0
  }
}
```

## Performance Metrics

### System Metrics

The system collects comprehensive metrics:

- **CPU**: Usage percentage, temperature, per-core usage
- **Memory**: Total, available, used, cached, swap usage
- **Battery**: Level, temperature, current, voltage, charging status
- **Storage**: Total, available, used, I/O throughput
- **Network**: Upload/download speeds, total bytes transferred
- **Processes**: Active/background process counts, top consumers

### Performance Targets

- **Memory Usage**: Keep below 85% under normal conditions
- **CPU Usage**: Maintain below 80% for sustained periods
- **Battery Life**: Optimize for all-day usage (12+ hours)
- **Thermal**: Keep CPU below 70°C, battery below 40°C
- **Response Time**: Maintain UI responsiveness under 16ms

## Troubleshooting

### Common Issues

1. **High Memory Usage**
   ```bash
   # Check memory consumers
   oaos-memory-optimizer --stats
   
   # Force garbage collection
   oaos-memory-optimizer --gc
   
   # Clear system caches
   oaos-memory-optimizer --clear-caches
   ```

2. **Poor Battery Life**
   ```bash
   # Check battery consumers
   oaos-battery-optimizer --top-consumers
   
   # Enable battery saver
   oaos-battery-optimizer --battery-saver
   
   # Check thermal status
   oaos-resource-monitor --cpu --battery
   ```

3. **System Slowdown**
   ```bash
   # Check system load
   oaos-resource-monitor --processes
   
   # Limit background processes
   oaos-process-manager --limit 5
   
   # Check thermal throttling
   oaos-resource-monitor --alerts
   ```

### Debug Mode

Enable debug logging for detailed performance analysis:

```bash
export OAOS_PERFORMANCE_DEBUG=1
oaos-resource-monitor --verbose
```

## Contributing

When contributing to the performance system:

1. Follow performance optimization best practices
2. Add comprehensive tests for new features
3. Update documentation for API changes
4. Consider impact on battery life and system responsiveness
5. Test on various hardware configurations

## License

The OAOS Performance System is part of the Open Android OS project and is licensed under the GPL v3 license.