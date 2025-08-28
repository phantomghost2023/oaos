#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>

namespace oaos {
namespace performance {

// Forward declarations
class MemoryOptimizer;
class BatteryOptimizer;
class ProcessScheduler;
class ResourceMonitor;

// Performance metrics
struct SystemMetrics {
    // CPU metrics
    double cpu_usage_percent;
    double cpu_temperature_celsius;
    std::vector<double> cpu_core_usage;
    
    // Memory metrics
    uint64_t total_memory_mb;
    uint64_t available_memory_mb;
    uint64_t used_memory_mb;
    uint64_t cached_memory_mb;
    uint64_t swap_used_mb;
    
    // Battery metrics
    double battery_level_percent;
    double battery_temperature_celsius;
    int battery_current_ma;
    int battery_voltage_mv;
    bool is_charging;
    std::chrono::seconds estimated_battery_life;
    
    // Storage metrics
    uint64_t storage_total_gb;
    uint64_t storage_available_gb;
    uint64_t storage_used_gb;
    double storage_io_read_mbps;
    double storage_io_write_mbps;
    
    // Network metrics
    uint64_t network_bytes_sent;
    uint64_t network_bytes_received;
    double network_upload_mbps;
    double network_download_mbps;
    
    // System metrics
    int active_processes;
    int background_processes;
    double system_load_average;
    std::chrono::system_clock::time_point timestamp;
};

// Process information
struct ProcessInfo {
    int pid;
    std::string name;
    std::string package_name;
    double cpu_usage_percent;
    uint64_t memory_usage_mb;
    uint64_t network_bytes_sent;
    uint64_t network_bytes_received;
    int priority;
    bool is_background;
    bool is_system_process;
    std::chrono::system_clock::time_point start_time;
};

// Performance optimization levels
enum class OptimizationLevel {
    PERFORMANCE,    // Maximum performance, higher power usage
    BALANCED,       // Balance between performance and battery
    BATTERY_SAVER,  // Maximum battery life, reduced performance
    CUSTOM          // User-defined optimization settings
};

// Memory optimization settings
struct MemoryOptimizationConfig {
    bool enable_aggressive_gc = false;
    bool enable_memory_compression = true;
    bool enable_swap_optimization = true;
    double low_memory_threshold_percent = 10.0;
    double critical_memory_threshold_percent = 5.0;
    int gc_frequency_seconds = 30;
    bool enable_app_hibernation = true;
    int hibernation_timeout_minutes = 30;
};

// Battery optimization settings
struct BatteryOptimizationConfig {
    bool enable_cpu_throttling = true;
    bool enable_background_app_limits = true;
    bool enable_display_optimization = true;
    bool enable_network_optimization = true;
    double cpu_throttle_threshold_percent = 20.0;
    int background_app_limit = 5;
    int display_brightness_limit_percent = 80;
    bool enable_adaptive_brightness = true;
    bool enable_doze_mode = true;
};

// Process scheduling settings
struct ProcessSchedulingConfig {
    bool enable_priority_scheduling = true;
    bool enable_background_limits = true;
    bool enable_thermal_throttling = true;
    int max_background_processes = 10;
    int foreground_process_priority = 0;
    int background_process_priority = 10;
    int system_process_priority = -10;
    double thermal_throttle_temperature = 70.0;
};

// Alert configuration
struct AlertConfig {
    bool enable_memory_alerts = true;
    bool enable_battery_alerts = true;
    bool enable_thermal_alerts = true;
    bool enable_performance_alerts = true;
    double memory_alert_threshold_percent = 15.0;
    double battery_alert_threshold_percent = 15.0;
    double thermal_alert_threshold_celsius = 65.0;
    double cpu_alert_threshold_percent = 90.0;
};

// Callback types
using MetricsCallback = std::function<void(const SystemMetrics& metrics)>;
using AlertCallback = std::function<void(const std::string& alert_type, 
                                       const std::string& message,
                                       const std::string& severity)>;
using ProcessCallback = std::function<void(const std::vector<ProcessInfo>& processes)>;

// Main performance manager class
class PerformanceManager {
public:
    PerformanceManager();
    ~PerformanceManager();

    // Initialization
    bool initialize();
    void shutdown();

    // Optimization level management
    bool setOptimizationLevel(OptimizationLevel level);
    OptimizationLevel getOptimizationLevel() const;
    bool setCustomOptimization(const MemoryOptimizationConfig& memory_config,
                              const BatteryOptimizationConfig& battery_config,
                              const ProcessSchedulingConfig& process_config);

    // System metrics
    SystemMetrics getCurrentMetrics();
    bool startMetricsCollection(MetricsCallback callback, 
                               std::chrono::seconds interval = std::chrono::seconds(5));
    void stopMetricsCollection();

    // Process management
    std::vector<ProcessInfo> getRunningProcesses();
    bool killProcess(int pid);
    bool setProcessPriority(int pid, int priority);
    bool hibernateProcess(int pid);
    bool wakeupProcess(int pid);
    std::vector<ProcessInfo> getBackgroundProcesses();
    bool limitBackgroundProcesses(int max_count);

    // Memory optimization
    bool optimizeMemory();
    bool forceGarbageCollection();
    uint64_t getAvailableMemory();
    bool enableMemoryCompression(bool enable);
    bool clearSystemCaches();

    // Battery optimization
    bool optimizeBattery();
    double getBatteryLevel();
    std::chrono::seconds getEstimatedBatteryLife();
    bool enableBatterySaver(bool enable);
    bool enableDozeMode(bool enable);
    bool setDisplayBrightness(int percent);

    // Thermal management
    double getCPUTemperature();
    double getBatteryTemperature();
    bool enableThermalThrottling(bool enable);
    bool isThermalThrottling();

    // Resource monitoring
    bool startResourceMonitoring(AlertCallback alert_callback);
    void stopResourceMonitoring();
    bool setAlertConfiguration(const AlertConfig& config);

    // Performance profiling
    bool startProfiling(const std::string& output_file);
    bool stopProfiling();
    std::string generatePerformanceReport();

    // System optimization
    bool optimizeSystemPerformance();
    bool optimizeIOPerformance();
    bool optimizeNetworkPerformance();
    bool defragmentStorage();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Memory management utilities
class MemoryManager {
public:
    static uint64_t getTotalMemory();
    static uint64_t getAvailableMemory();
    static uint64_t getUsedMemory();
    static double getMemoryUsagePercent();
    static bool isLowMemory();
    static bool isCriticalMemory();
    static std::vector<ProcessInfo> getTopMemoryConsumers(int count = 10);
    static bool reclaimMemory(uint64_t target_mb);
};

// Battery management utilities
class BatteryManager {
public:
    static double getBatteryLevel();
    static bool isCharging();
    static int getBatteryCurrent();
    static int getBatteryVoltage();
    static double getBatteryTemperature();
    static std::chrono::seconds getEstimatedBatteryLife();
    static std::vector<ProcessInfo> getTopBatteryConsumers(int count = 10);
    static bool enablePowerSaving(bool enable);
};

// Process management utilities
class ProcessManager {
public:
    static std::vector<ProcessInfo> getAllProcesses();
    static std::vector<ProcessInfo> getBackgroundProcesses();
    static std::vector<ProcessInfo> getForegroundProcesses();
    static ProcessInfo getProcessInfo(int pid);
    static bool killProcess(int pid);
    static bool setProcessPriority(int pid, int priority);
    static bool isProcessRunning(int pid);
    static std::vector<ProcessInfo> getTopCPUConsumers(int count = 10);
};

// System resource utilities
class ResourceUtils {
public:
    static double getCPUUsage();
    static std::vector<double> getCPUCoreUsage();
    static double getCPUTemperature();
    static double getSystemLoadAverage();
    static uint64_t getDiskUsage(const std::string& path);
    static uint64_t getNetworkBytesTransferred();
    static bool isSystemUnderLoad();
    static std::string getSystemInfo();
};

} // namespace performance
} // namespace oaos