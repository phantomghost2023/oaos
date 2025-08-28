#include "memory_optimizer.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <thread>
#include <chrono>

namespace oaos {
namespace performance {

class MemoryOptimizer::Impl {
public:
    MemoryOptimizationConfig config_;
    std::thread gc_thread_;
    std::mutex gc_mutex_;
    std::condition_variable gc_cv_;
    bool gc_running_ = false;
    bool shutdown_requested_ = false;
    
    // Memory statistics
    uint64_t total_memory_mb_ = 0;
    uint64_t last_gc_time_ = 0;
    std::vector<int> hibernated_processes_;

    bool initialize(const MemoryOptimizationConfig& config) {
        config_ = config;
        
        // Get total system memory
        total_memory_mb_ = getTotalSystemMemory();
        
        // Start garbage collection thread
        if (config_.gc_frequency_seconds > 0) {
            startGarbageCollectionThread();
        }
        
        return true;
    }

    void shutdown() {
        shutdown_requested_ = true;
        
        // Stop garbage collection thread
        stopGarbageCollectionThread();
        
        // Wake up hibernated processes
        wakeupAllHibernatedProcesses();
    }

    bool forceGarbageCollection() {
        try {
            // Trigger system garbage collection
            triggerSystemGC();
            
            // Clear page cache
            clearPageCache();
            
            // Compact memory
            compactMemory();
            
            last_gc_time_ = getCurrentTimeMs();
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool clearSystemCaches() {
        try {
            // Clear page cache
            clearPageCache();
            
            // Clear dentry and inode caches
            clearDentryInodeCache();
            
            // Clear buffer cache
            clearBufferCache();
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool compressMemory() {
        if (!config_.enable_memory_compression) {
            return false;
        }
        
        try {
            // Enable zRAM if available
            enableZRAM();
            
            // Compress inactive memory pages
            compressInactivePages();
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool hibernateInactiveApps() {
        if (!config_.enable_app_hibernation) {
            return false;
        }
        
        try {
            auto processes = getInactiveProcesses();
            
            for (const auto& process : processes) {
                if (shouldHibernateProcess(process)) {
                    hibernateProcess(process.pid);
                }
            }
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    uint64_t getAvailableMemory() {
        return readMemoryInfo("MemAvailable");
    }

    uint64_t getUsedMemory() {
        uint64_t total = getTotalSystemMemory();
        uint64_t available = getAvailableMemory();
        return total - available;
    }

    bool isLowMemory() {
        double usage_percent = (getUsedMemory() * 100.0) / total_memory_mb_;
        return usage_percent > (100.0 - config_.low_memory_threshold_percent);
    }

    bool isCriticalMemory() {
        double usage_percent = (getUsedMemory() * 100.0) / total_memory_mb_;
        return usage_percent > (100.0 - config_.critical_memory_threshold_percent);
    }

    std::vector<ProcessInfo> getTopMemoryConsumers(int count) {
        auto processes = getAllProcesses();
        
        // Sort by memory usage
        std::sort(processes.begin(), processes.end(),
            [](const ProcessInfo& a, const ProcessInfo& b) {
                return a.memory_usage_mb > b.memory_usage_mb;
            });
        
        if (processes.size() > static_cast<size_t>(count)) {
            processes.resize(count);
        }
        
        return processes;
    }

    bool reclaimMemory(uint64_t target_mb) {
        try {
            uint64_t initial_available = getAvailableMemory();
            uint64_t target_available = initial_available + target_mb;
            
            // Step 1: Clear caches
            clearSystemCaches();
            
            uint64_t current_available = getAvailableMemory();
            if (current_available >= target_available) {
                return true;
            }
            
            // Step 2: Force garbage collection
            forceGarbageCollection();
            
            current_available = getAvailableMemory();
            if (current_available >= target_available) {
                return true;
            }
            
            // Step 3: Hibernate inactive apps
            hibernateInactiveApps();
            
            current_available = getAvailableMemory();
            if (current_available >= target_available) {
                return true;
            }
            
            // Step 4: Kill low-priority background processes
            killLowPriorityProcesses(target_mb - (current_available - initial_available));
            
            return getAvailableMemory() >= target_available;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

private:
    uint64_t getTotalSystemMemory() {
        return readMemoryInfo("MemTotal");
    }

    uint64_t readMemoryInfo(const std::string& field) {
        std::ifstream file("/proc/meminfo");
        std::string line;
        
        while (std::getline(file, line)) {
            if (line.find(field) == 0) {
                std::istringstream iss(line);
                std::string name, unit;
                uint64_t value;
                iss >> name >> value >> unit;
                
                // Convert from KB to MB
                return value / 1024;
            }
        }
        
        return 0;
    }

    void startGarbageCollectionThread() {
        gc_running_ = true;
        gc_thread_ = std::thread(&Impl::garbageCollectionWorker, this);
    }

    void stopGarbageCollectionThread() {
        {
            std::lock_guard<std::mutex> lock(gc_mutex_);
            gc_running_ = false;
        }
        gc_cv_.notify_all();
        
        if (gc_thread_.joinable()) {
            gc_thread_.join();
        }
    }

    void garbageCollectionWorker() {
        while (true) {
            std::unique_lock<std::mutex> lock(gc_mutex_);
            
            if (gc_cv_.wait_for(lock, std::chrono::seconds(config_.gc_frequency_seconds),
                [this] { return !gc_running_ || shutdown_requested_; })) {
                break; // Shutdown requested
            }
            
            if (!gc_running_) {
                break;
            }
            
            lock.unlock();
            
            // Perform garbage collection if memory is low
            if (isLowMemory()) {
                forceGarbageCollection();
            }
            
            // Hibernate inactive apps if enabled
            if (config_.enable_app_hibernation) {
                hibernateInactiveApps();
            }
        }
    }

    void triggerSystemGC() {
        // Trigger garbage collection in various subsystems
        
        // Android Runtime garbage collection
        system("am broadcast -a android.intent.action.TRIM_MEMORY --ei level 80");
        
        // Kernel memory compaction
        std::ofstream compact_file("/proc/sys/vm/compact_memory");
        if (compact_file.is_open()) {
            compact_file << "1";
        }
    }

    void clearPageCache() {
        std::ofstream drop_caches("/proc/sys/vm/drop_caches");
        if (drop_caches.is_open()) {
            drop_caches << "1"; // Clear page cache
        }
    }

    void clearDentryInodeCache() {
        std::ofstream drop_caches("/proc/sys/vm/drop_caches");
        if (drop_caches.is_open()) {
            drop_caches << "2"; // Clear dentry and inode caches
        }
    }

    void clearBufferCache() {
        std::ofstream drop_caches("/proc/sys/vm/drop_caches");
        if (drop_caches.is_open()) {
            drop_caches << "3"; // Clear page cache, dentry and inode caches
        }
    }

    void compactMemory() {
        // Trigger memory compaction
        std::ofstream compact_file("/proc/sys/vm/compact_memory");
        if (compact_file.is_open()) {
            compact_file << "1";
        }
    }

    bool enableZRAM() {
        try {
            // Check if zRAM is available
            if (!std::filesystem::exists("/dev/zram0")) {
                // Load zRAM module
                system("modprobe zram");
            }
            
            if (std::filesystem::exists("/dev/zram0")) {
                // Configure zRAM size (25% of total memory)
                uint64_t zram_size = (total_memory_mb_ * 1024 * 1024) / 4;
                
                std::ofstream disksize_file("/sys/block/zram0/disksize");
                if (disksize_file.is_open()) {
                    disksize_file << zram_size;
                }
                
                // Enable zRAM as swap
                system("mkswap /dev/zram0");
                system("swapon /dev/zram0");
                
                return true;
            }
            
        } catch (const std::exception& e) {
            // zRAM not available or failed to configure
        }
        
        return false;
    }

    void compressInactivePages() {
        // Force memory reclaim to compress inactive pages
        std::ofstream reclaim_file("/proc/sys/vm/drop_caches");
        if (reclaim_file.is_open()) {
            reclaim_file << "1";
        }
        
        // Trigger memory compaction
        compactMemory();
    }

    std::vector<ProcessInfo> getInactiveProcesses() {
        auto all_processes = getAllProcesses();
        std::vector<ProcessInfo> inactive_processes;
        
        auto current_time = getCurrentTimeMs();
        uint64_t hibernation_timeout_ms = config_.hibernation_timeout_minutes * 60 * 1000;
        
        for (const auto& process : all_processes) {
            if (process.is_background && !process.is_system_process) {
                auto process_age = current_time - std::chrono::duration_cast<std::chrono::milliseconds>(
                    process.start_time.time_since_epoch()).count();
                
                if (process_age > hibernation_timeout_ms) {
                    inactive_processes.push_back(process);
                }
            }
        }
        
        return inactive_processes;
    }

    bool shouldHibernateProcess(const ProcessInfo& process) {
        // Don't hibernate system processes
        if (process.is_system_process) {
            return false;
        }
        
        // Don't hibernate if already hibernated
        if (std::find(hibernated_processes_.begin(), hibernated_processes_.end(), 
                     process.pid) != hibernated_processes_.end()) {
            return false;
        }
        
        // Don't hibernate high-priority processes
        if (process.priority < 5) {
            return false;
        }
        
        // Don't hibernate processes using significant CPU
        if (process.cpu_usage_percent > 5.0) {
            return false;
        }
        
        return true;
    }

    bool hibernateProcess(int pid) {
        try {
            // Send SIGSTOP to pause the process
            if (kill(pid, SIGSTOP) == 0) {
                hibernated_processes_.push_back(pid);
                return true;
            }
        } catch (const std::exception& e) {
            // Process might have already exited
        }
        
        return false;
    }

    bool wakeupProcess(int pid) {
        try {
            // Send SIGCONT to resume the process
            if (kill(pid, SIGCONT) == 0) {
                hibernated_processes_.erase(
                    std::remove(hibernated_processes_.begin(), hibernated_processes_.end(), pid),
                    hibernated_processes_.end());
                return true;
            }
        } catch (const std::exception& e) {
            // Process might have exited
        }
        
        return false;
    }

    void wakeupAllHibernatedProcesses() {
        for (int pid : hibernated_processes_) {
            wakeupProcess(pid);
        }
        hibernated_processes_.clear();
    }

    std::vector<ProcessInfo> getAllProcesses() {
        std::vector<ProcessInfo> processes;
        
        try {
            for (const auto& entry : std::filesystem::directory_iterator("/proc")) {
                if (entry.is_directory()) {
                    std::string dirname = entry.path().filename().string();
                    
                    // Check if directory name is a PID (all digits)
                    if (std::all_of(dirname.begin(), dirname.end(), ::isdigit)) {
                        int pid = std::stoi(dirname);
                        ProcessInfo info = getProcessInfo(pid);
                        if (info.pid > 0) {
                            processes.push_back(info);
                        }
                    }
                }
            }
        } catch (const std::exception& e) {
            // Error reading /proc
        }
        
        return processes;
    }

    ProcessInfo getProcessInfo(int pid) {
        ProcessInfo info = {};
        info.pid = pid;
        
        try {
            // Read process name from /proc/pid/comm
            std::ifstream comm_file("/proc/" + std::to_string(pid) + "/comm");
            if (comm_file.is_open()) {
                std::getline(comm_file, info.name);
            }
            
            // Read memory usage from /proc/pid/status
            std::ifstream status_file("/proc/" + std::to_string(pid) + "/status");
            std::string line;
            while (std::getline(status_file, line)) {
                if (line.find("VmRSS:") == 0) {
                    std::istringstream iss(line);
                    std::string field, unit;
                    uint64_t value;
                    iss >> field >> value >> unit;
                    info.memory_usage_mb = value / 1024; // Convert KB to MB
                    break;
                }
            }
            
            // Determine if process is background
            info.is_background = (info.name.find("background") != std::string::npos) ||
                               (info.name.find("service") != std::string::npos);
            
            // Determine if process is system process
            info.is_system_process = (pid < 1000) || 
                                   (info.name.find("system") != std::string::npos);
            
        } catch (const std::exception& e) {
            // Error reading process info
            info.pid = 0; // Mark as invalid
        }
        
        return info;
    }

    void killLowPriorityProcesses(uint64_t target_mb) {
        auto processes = getAllProcesses();
        
        // Sort by priority (higher priority value = lower priority)
        std::sort(processes.begin(), processes.end(),
            [](const ProcessInfo& a, const ProcessInfo& b) {
                return a.priority > b.priority;
            });
        
        uint64_t freed_mb = 0;
        for (const auto& process : processes) {
            if (freed_mb >= target_mb) {
                break;
            }
            
            // Only kill non-system background processes
            if (process.is_background && !process.is_system_process && process.priority > 10) {
                if (kill(process.pid, SIGTERM) == 0) {
                    freed_mb += process.memory_usage_mb;
                    
                    // Give process time to exit gracefully
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    
                    // Force kill if still running
                    kill(process.pid, SIGKILL);
                }
            }
        }
    }

    uint64_t getCurrentTimeMs() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    }
};

MemoryOptimizer::MemoryOptimizer() : pImpl(std::make_unique<Impl>()) {}

MemoryOptimizer::~MemoryOptimizer() = default;

bool MemoryOptimizer::initialize(const MemoryOptimizationConfig& config) {
    return pImpl->initialize(config);
}

void MemoryOptimizer::shutdown() {
    pImpl->shutdown();
}

bool MemoryOptimizer::forceGarbageCollection() {
    return pImpl->forceGarbageCollection();
}

bool MemoryOptimizer::clearSystemCaches() {
    return pImpl->clearSystemCaches();
}

bool MemoryOptimizer::compressMemory() {
    return pImpl->compressMemory();
}

bool MemoryOptimizer::hibernateInactiveApps() {
    return pImpl->hibernateInactiveApps();
}

// Static utility functions
uint64_t MemoryManager::getTotalMemory() {
    std::ifstream file("/proc/meminfo");
    std::string line;
    
    while (std::getline(file, line)) {
        if (line.find("MemTotal") == 0) {
            std::istringstream iss(line);
            std::string name, unit;
            uint64_t value;
            iss >> name >> value >> unit;
            return value / 1024; // Convert KB to MB
        }
    }
    
    return 0;
}

uint64_t MemoryManager::getAvailableMemory() {
    std::ifstream file("/proc/meminfo");
    std::string line;
    
    while (std::getline(file, line)) {
        if (line.find("MemAvailable") == 0) {
            std::istringstream iss(line);
            std::string name, unit;
            uint64_t value;
            iss >> name >> value >> unit;
            return value / 1024; // Convert KB to MB
        }
    }
    
    return 0;
}

uint64_t MemoryManager::getUsedMemory() {
    return getTotalMemory() - getAvailableMemory();
}

double MemoryManager::getMemoryUsagePercent() {
    uint64_t total = getTotalMemory();
    if (total == 0) return 0.0;
    
    return (getUsedMemory() * 100.0) / total;
}

bool MemoryManager::isLowMemory() {
    return getMemoryUsagePercent() > 85.0;
}

bool MemoryManager::isCriticalMemory() {
    return getMemoryUsagePercent() > 95.0;
}

} // namespace performance
} // namespace oaos