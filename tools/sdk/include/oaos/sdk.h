#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <chrono>

namespace oaos {
namespace sdk {

// Forward declarations
class ProjectManager;
class BuildSystem;
class Debugger;
class Profiler;
class DeviceEmulator;
class CodeSigner;

// Project types
enum class ProjectType {
    NATIVE_CPP,
    NATIVE_RUST,
    FLUTTER,
    REACT_NATIVE,
    WEB_APP,
    SYSTEM_SERVICE
};

// Build configurations
enum class BuildConfiguration {
    DEBUG,
    RELEASE,
    PROFILE
};

// Target architectures
enum class TargetArchitecture {
    ARM64,
    ARM32,
    X86_64,
    X86
};

// Project configuration
struct ProjectConfig {
    std::string name;
    std::string package_name;
    std::string version;
    ProjectType type;
    TargetArchitecture target_arch;
    std::string author;
    std::string description;
    std::vector<std::string> dependencies;
    std::map<std::string, std::string> metadata;
};

// Build options
struct BuildOptions {
    BuildConfiguration config = BuildConfiguration::DEBUG;
    TargetArchitecture target_arch = TargetArchitecture::ARM64;
    bool enable_optimization = false;
    bool enable_debugging = true;
    bool enable_profiling = false;
    std::vector<std::string> additional_flags;
    std::string output_directory;
};

// Debug session configuration
struct DebugConfig {
    std::string target_executable;
    std::string target_device; // "emulator" or device ID
    std::vector<std::string> breakpoints;
    std::map<std::string, std::string> environment_variables;
    bool enable_memory_debugging = false;
    bool enable_performance_profiling = false;
};

// Profiling configuration
struct ProfileConfig {
    std::string target_executable;
    std::string target_device;
    std::chrono::seconds duration{60};
    bool profile_cpu = true;
    bool profile_memory = true;
    bool profile_network = false;
    bool profile_disk_io = false;
    std::string output_file;
};

// Emulator configuration
struct EmulatorConfig {
    std::string device_name;
    std::string system_image;
    int screen_width = 1080;
    int screen_height = 2340;
    int memory_mb = 4096;
    int storage_gb = 64;
    bool enable_gpu = true;
    bool enable_audio = true;
    bool enable_camera = false;
    std::string network_mode = "nat"; // nat, bridge, host
};

// Code signing configuration
struct SigningConfig {
    std::string certificate_path;
    std::string private_key_path;
    std::string key_password;
    std::string signing_algorithm = "SHA256withRSA";
    bool timestamp_signature = true;
    std::string timestamp_server;
};

// Publishing configuration
struct PublishConfig {
    std::string store_name; // "oaos-store", "f-droid", etc.
    std::string api_key;
    std::string app_package_path;
    std::string release_notes;
    std::vector<std::string> screenshots;
    std::string category;
    bool is_beta_release = false;
};

// Progress callback types
using ProgressCallback = std::function<void(const std::string& operation, 
                                          int current, 
                                          int total)>;

using LogCallback = std::function<void(const std::string& level, 
                                     const std::string& message)>;

// Main SDK Manager class
class SDKManager {
public:
    SDKManager();
    ~SDKManager();

    // Initialization
    bool initialize(const std::string& sdk_path);
    void shutdown();

    // Project management
    bool createProject(const ProjectConfig& config, const std::string& output_path);
    bool loadProject(const std::string& project_path);
    ProjectConfig getProjectConfig() const;
    bool updateProjectConfig(const ProjectConfig& config);

    // Build system
    bool buildProject(const BuildOptions& options, 
                     ProgressCallback progress_cb = nullptr,
                     LogCallback log_cb = nullptr);
    bool cleanProject();
    std::vector<std::string> getAvailableTargets();

    // Debugging
    bool startDebugSession(const DebugConfig& config);
    bool stopDebugSession();
    bool isDebugging() const;
    std::vector<std::string> getDebugOutput();

    // Profiling
    bool startProfiling(const ProfileConfig& config);
    bool stopProfiling();
    bool isProfileActive() const;
    std::string getProfileReport();

    // Emulator management
    bool createEmulator(const EmulatorConfig& config);
    bool startEmulator(const std::string& emulator_name);
    bool stopEmulator(const std::string& emulator_name);
    std::vector<std::string> listEmulators();
    bool isEmulatorRunning(const std::string& emulator_name);

    // Code signing and publishing
    bool signApplication(const std::string& app_path, 
                        const SigningConfig& config);
    bool publishApplication(const PublishConfig& config,
                          ProgressCallback progress_cb = nullptr);

    // Documentation generation
    bool generateDocumentation(const std::string& source_path,
                             const std::string& output_path,
                             const std::string& format = "html");

    // SDK utilities
    std::string getSDKVersion() const;
    std::vector<std::string> getInstalledComponents();
    bool installComponent(const std::string& component_name);
    bool updateSDK();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Project template manager
class TemplateManager {
public:
    TemplateManager();
    ~TemplateManager();

    // Template management
    std::vector<std::string> getAvailableTemplates(ProjectType type);
    bool createFromTemplate(const std::string& template_name,
                          const ProjectConfig& config,
                          const std::string& output_path);
    bool installTemplate(const std::string& template_path);
    bool removeTemplate(const std::string& template_name);

    // Custom templates
    bool createCustomTemplate(const std::string& source_path,
                            const std::string& template_name,
                            const std::string& description);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Development tools interface
class DevTools {
public:
    DevTools();
    ~DevTools();

    // Log analysis
    std::vector<std::string> analyzeLogs(const std::string& log_file,
                                       const std::string& filter = "");
    bool startLogMonitoring(const std::string& device_id,
                          LogCallback log_cb);
    void stopLogMonitoring();

    // Performance monitoring
    struct PerformanceMetrics {
        double cpu_usage;
        uint64_t memory_usage_mb;
        uint64_t network_bytes_sent;
        uint64_t network_bytes_received;
        uint64_t disk_bytes_read;
        uint64_t disk_bytes_written;
        int fps; // For UI applications
    };

    PerformanceMetrics getPerformanceMetrics(const std::string& process_name);
    bool startPerformanceMonitoring(const std::string& process_name,
                                  std::function<void(const PerformanceMetrics&)> callback);
    void stopPerformanceMonitoring();

    // Memory analysis
    struct MemoryReport {
        uint64_t total_allocated;
        uint64_t total_freed;
        uint64_t current_usage;
        uint64_t peak_usage;
        std::vector<std::string> leak_candidates;
    };

    MemoryReport analyzeMemoryUsage(const std::string& process_name);
    bool detectMemoryLeaks(const std::string& process_name);

    // Network analysis
    struct NetworkActivity {
        std::string destination;
        uint64_t bytes_sent;
        uint64_t bytes_received;
        std::string protocol;
        std::chrono::system_clock::time_point timestamp;
    };

    std::vector<NetworkActivity> getNetworkActivity(const std::string& process_name);
    bool monitorNetworkTraffic(const std::string& process_name,
                             std::function<void(const NetworkActivity&)> callback);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Utility functions
std::string getOAOSVersion();
std::string getSDKPath();
bool isValidPackageName(const std::string& package_name);
std::string generatePackageName(const std::string& app_name, const std::string& author);
std::vector<std::string> getSystemRequirements();
bool checkSystemRequirements();

} // namespace sdk
} // namespace oaos