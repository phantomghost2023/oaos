#include "oaos/performance.h"
#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <signal.h>

using namespace oaos::performance;

bool monitoring_active = false;
PerformanceManager* global_manager = nullptr;

void signalHandler(int signal) {
    if (signal == SIGINT) {
        std::cout << "\nStopping resource monitoring..." << std::endl;
        monitoring_active = false;
        if (global_manager) {
            global_manager->stopMetricsCollection();
            global_manager->stopResourceMonitoring();
        }
    }
}

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]\n";
    std::cout << "\nOptions:\n";
    std::cout << "  --interval <seconds>  Monitoring interval (default: 5)\n";
    std::cout << "  --alerts              Enable alert notifications\n";
    std::cout << "  --processes           Show top resource-consuming processes\n";
    std::cout << "  --battery             Show detailed battery information\n";
    std::cout << "  --memory              Show detailed memory information\n";
    std::cout << "  --cpu                 Show detailed CPU information\n";
    std::cout << "  --output <file>       Save monitoring data to file\n";
    std::cout << "  --help                Show this help message\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << program_name << " --interval 10 --alerts\n";
    std::cout << "  " << program_name << " --processes --battery\n";
}

void printSystemMetrics(const SystemMetrics& metrics) {
    std::cout << "\033[2J\033[H"; // Clear screen and move cursor to top
    
    std::cout << "OAOS Resource Monitor - " 
              << std::put_time(std::localtime(&std::chrono::system_clock::to_time_t(metrics.timestamp)), 
                              "%Y-%m-%d %H:%M:%S") << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    // CPU Information
    std::cout << "CPU Usage: " << std::fixed << std::setprecision(1) 
              << metrics.cpu_usage_percent << "%" << std::endl;
    std::cout << "CPU Temperature: " << metrics.cpu_temperature_celsius << "°C" << std::endl;
    
    if (!metrics.cpu_core_usage.empty()) {
        std::cout << "CPU Cores: ";
        for (size_t i = 0; i < metrics.cpu_core_usage.size(); ++i) {
            std::cout << "Core" << i << ":" << std::setprecision(0) 
                      << metrics.cpu_core_usage[i] << "% ";
        }
        std::cout << std::endl;
    }
    
    std::cout << std::endl;
    
    // Memory Information
    std::cout << "Memory Usage: " << metrics.used_memory_mb << "/" 
              << metrics.total_memory_mb << " MB ("
              << std::setprecision(1) << (metrics.used_memory_mb * 100.0 / metrics.total_memory_mb) 
              << "%)" << std::endl;
    std::cout << "Available Memory: " << metrics.available_memory_mb << " MB" << std::endl;
    std::cout << "Cached Memory: " << metrics.cached_memory_mb << " MB" << std::endl;
    
    if (metrics.swap_used_mb > 0) {
        std::cout << "Swap Usage: " << metrics.swap_used_mb << " MB" << std::endl;
    }
    
    std::cout << std::endl;
    
    // Battery Information
    std::cout << "Battery Level: " << std::setprecision(1) 
              << metrics.battery_level_percent << "%" 
              << (metrics.is_charging ? " (Charging)" : "") << std::endl;
    std::cout << "Battery Temperature: " << metrics.battery_temperature_celsius << "°C" << std::endl;
    std::cout << "Battery Current: " << metrics.battery_current_ma << " mA" << std::endl;
    std::cout << "Battery Voltage: " << metrics.battery_voltage_mv << " mV" << std::endl;
    
    if (metrics.estimated_battery_life.count() > 0) {
        int hours = metrics.estimated_battery_life.count() / 3600;
        int minutes = (metrics.estimated_battery_life.count() % 3600) / 60;
        std::cout << "Estimated Battery Life: " << hours << "h " << minutes << "m" << std::endl;
    }
    
    std::cout << std::endl;
    
    // Storage Information
    std::cout << "Storage Usage: " << metrics.storage_used_gb << "/" 
              << metrics.storage_total_gb << " GB ("
              << std::setprecision(1) << (metrics.storage_used_gb * 100.0 / metrics.storage_total_gb) 
              << "%)" << std::endl;
    std::cout << "Available Storage: " << metrics.storage_available_gb << " GB" << std::endl;
    
    if (metrics.storage_io_read_mbps > 0 || metrics.storage_io_write_mbps > 0) {
        std::cout << "Storage I/O: Read " << std::setprecision(1) 
                  << metrics.storage_io_read_mbps << " MB/s, Write " 
                  << metrics.storage_io_write_mbps << " MB/s" << std::endl;
    }
    
    std::cout << std::endl;
    
    // Network Information
    if (metrics.network_upload_mbps > 0 || metrics.network_download_mbps > 0) {
        std::cout << "Network: Upload " << std::setprecision(1) 
                  << metrics.network_upload_mbps << " MB/s, Download " 
                  << metrics.network_download_mbps << " MB/s" << std::endl;
        std::cout << "Network Total: Sent " << (metrics.network_bytes_sent / (1024 * 1024)) 
                  << " MB, Received " << (metrics.network_bytes_received / (1024 * 1024)) << " MB" << std::endl;
        std::cout << std::endl;
    }
    
    // System Information
    std::cout << "Active Processes: " << metrics.active_processes << std::endl;
    std::cout << "Background Processes: " << metrics.background_processes << std::endl;
    std::cout << "System Load Average: " << std::setprecision(2) 
              << metrics.system_load_average << std::endl;
    
    std::cout << std::endl;
    std::cout << "Press Ctrl+C to stop monitoring..." << std::endl;
}

void printTopProcesses(PerformanceManager& manager, bool show_cpu, bool show_memory, bool show_battery) {
    std::cout << "\nTop Resource Consumers:" << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    
    if (show_cpu) {
        auto top_cpu = ProcessManager::getTopCPUConsumers(5);
        std::cout << "Top CPU Consumers:" << std::endl;
        std::cout << std::left << std::setw(20) << "Process" 
                  << std::setw(10) << "PID" 
                  << std::setw(15) << "CPU %" << std::endl;
        
        for (const auto& process : top_cpu) {
            std::cout << std::left << std::setw(20) << process.name
                      << std::setw(10) << process.pid
                      << std::setw(15) << std::fixed << std::setprecision(1) 
                      << process.cpu_usage_percent << std::endl;
        }
        std::cout << std::endl;
    }
    
    if (show_memory) {
        auto top_memory = MemoryManager::getTopMemoryConsumers(5);
        std::cout << "Top Memory Consumers:" << std::endl;
        std::cout << std::left << std::setw(20) << "Process" 
                  << std::setw(10) << "PID" 
                  << std::setw(15) << "Memory (MB)" << std::endl;
        
        for (const auto& process : top_memory) {
            std::cout << std::left << std::setw(20) << process.name
                      << std::setw(10) << process.pid
                      << std::setw(15) << process.memory_usage_mb << std::endl;
        }
        std::cout << std::endl;
    }
    
    if (show_battery) {
        auto top_battery = BatteryManager::getTopBatteryConsumers(5);
        std::cout << "Top Battery Consumers:" << std::endl;
        std::cout << std::left << std::setw(20) << "Process" 
                  << std::setw(10) << "PID" 
                  << std::setw(15) << "Power Usage" << std::endl;
        
        for (const auto& process : top_battery) {
            std::cout << std::left << std::setw(20) << process.name
                      << std::setw(10) << process.pid
                      << std::setw(15) << "Estimated" << std::endl; // Power usage would be calculated
        }
        std::cout << std::endl;
    }
}

void alertCallback(const std::string& alert_type, const std::string& message, const std::string& severity) {
    std::cout << "\n[ALERT] " << severity << " - " << alert_type << ": " << message << std::endl;
}

int main(int argc, char* argv[]) {
    int interval = 5;
    bool enable_alerts = false;
    bool show_processes = false;
    bool show_battery = false;
    bool show_memory = false;
    bool show_cpu = false;
    std::string output_file;
    bool show_help = false;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--interval" && i + 1 < argc) {
            interval = std::stoi(argv[++i]);
        } else if (arg == "--alerts") {
            enable_alerts = true;
        } else if (arg == "--processes") {
            show_processes = true;
        } else if (arg == "--battery") {
            show_battery = true;
        } else if (arg == "--memory") {
            show_memory = true;
        } else if (arg == "--cpu") {
            show_cpu = true;
        } else if (arg == "--output" && i + 1 < argc) {
            output_file = argv[++i];
        } else if (arg == "--help") {
            show_help = true;
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    if (show_help) {
        printUsage(argv[0]);
        return 0;
    }
    
    // Initialize performance manager
    PerformanceManager manager;
    global_manager = &manager;
    
    if (!manager.initialize()) {
        std::cerr << "Failed to initialize performance manager" << std::endl;
        return 1;
    }
    
    // Set up signal handler
    signal(SIGINT, signalHandler);
    
    monitoring_active = true;
    
    std::cout << "Starting OAOS Resource Monitor..." << std::endl;
    std::cout << "Monitoring interval: " << interval << " seconds" << std::endl;
    
    if (enable_alerts) {
        std::cout << "Alert notifications: enabled" << std::endl;
        manager.startResourceMonitoring(alertCallback);
    }
    
    if (!output_file.empty()) {
        std::cout << "Output file: " << output_file << std::endl;
    }
    
    std::cout << std::endl;
    
    // Start metrics collection
    auto metrics_callback = [&](const SystemMetrics& metrics) {
        if (!monitoring_active) return;
        
        printSystemMetrics(metrics);
        
        if (show_processes) {
            printTopProcesses(manager, show_cpu || (!show_memory && !show_battery), 
                            show_memory, show_battery);
        }
        
        // Save to file if specified
        if (!output_file.empty()) {
            // TODO: Implement CSV or JSON output
        }
    };
    
    manager.startMetricsCollection(metrics_callback, std::chrono::seconds(interval));
    
    // Keep running until interrupted
    while (monitoring_active) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    std::cout << "Resource monitoring stopped." << std::endl;
    
    manager.shutdown();
    return 0;
}