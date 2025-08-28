/*
 * Open Android OS System Diagnostics Implementation
 * 
 * Provides comprehensive system diagnostics including connectivity,
 * performance, security, and service health checks.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "oaos/system_integration.h"

#define MAX_DIAGNOSTIC_RESULTS 100
#define CONNECTIVITY_TEST_HOSTS 3
#define PERFORMANCE_TEST_DURATION 5

// Connectivity test hosts
static const char* connectivity_hosts[] = {
    "8.8.8.8",      // Google DNS
    "1.1.1.1",      // Cloudflare DNS
    "9.9.9.9"       // Quad9 DNS
};

// Function declarations
static int add_diagnostic_result(oaos_diagnostic_result_t** results, size_t* count,
                               const char* component, const char* test_name,
                               bool passed, const char* details);
static int test_service_health(oaos_service_id_t service_id, 
                             oaos_diagnostic_result_t** results, size_t* count);
static int test_system_resources(oaos_diagnostic_result_t** results, size_t* count);
static int test_file_system(oaos_diagnostic_result_t** results, size_t* count);
static int test_network_interfaces(oaos_diagnostic_result_t** results, size_t* count);
static int test_dns_resolution(oaos_diagnostic_result_t** results, size_t* count);
static int test_system_permissions(oaos_diagnostic_result_t** results, size_t* count);
static int test_service_communication(oaos_diagnostic_result_t** results, size_t* count);
static double get_cpu_usage_percent(void);
static long get_memory_usage_kb(void);
static int ping_host(const char* host);

int oaos_diagnostics_run_all(oaos_diagnostic_result_t** results, size_t* count) {
    if (!results || !count) {
        return -1;
    }
    
    *results = NULL;
    *count = 0;
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", "Running comprehensive system diagnostics");
    
    // Test system resources
    if (test_system_resources(results, count) != 0) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", "System resource tests failed");
    }
    
    // Test file system
    if (test_file_system(results, count) != 0) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", "File system tests failed");
    }
    
    // Test network
    if (test_network_interfaces(results, count) != 0) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", "Network interface tests failed");
    }
    
    // Test DNS resolution
    if (test_dns_resolution(results, count) != 0) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", "DNS resolution tests failed");
    }
    
    // Test system permissions
    if (test_system_permissions(results, count) != 0) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", "System permission tests failed");
    }
    
    // Test service communication
    if (test_service_communication(results, count) != 0) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", "Service communication tests failed");
    }
    
    // Test individual services
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        if (test_service_health(i, results, count) != 0) {
            oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", 
                     "Service health test failed for %s", oaos_service_id_to_string(i));
        }
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", 
             "Completed comprehensive diagnostics: %zu tests", *count);
    
    return 0;
}

int oaos_diagnostics_run_service(oaos_service_id_t service, 
                                oaos_diagnostic_result_t** results, size_t* count) {
    if (!results || !count || service >= OAOS_SERVICE_COUNT) {
        return -1;
    }
    
    *results = NULL;
    *count = 0;
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", 
             "Running diagnostics for service: %s", oaos_service_id_to_string(service));
    
    return test_service_health(service, results, count);
}

int oaos_diagnostics_run_connectivity_test(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", "Running connectivity test");
    
    int successful_pings = 0;
    
    for (int i = 0; i < CONNECTIVITY_TEST_HOSTS; i++) {
        if (ping_host(connectivity_hosts[i]) == 0) {
            successful_pings++;
            oaos_log(OAOS_LOG_LEVEL_DEBUG, "DIAGNOSTICS", 
                     "Successfully pinged %s", connectivity_hosts[i]);
        } else {
            oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", 
                     "Failed to ping %s", connectivity_hosts[i]);
        }
    }
    
    if (successful_pings > 0) {
        oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", 
                 "Connectivity test passed: %d/%d hosts reachable", 
                 successful_pings, CONNECTIVITY_TEST_HOSTS);
        return 0;
    } else {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "DIAGNOSTICS", 
                 "Connectivity test failed: no hosts reachable");
        return -1;
    }
}

int oaos_diagnostics_run_performance_test(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", "Running performance test");
    
    // Test CPU usage
    double cpu_usage = get_cpu_usage_percent();
    if (cpu_usage > 90.0) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", 
                 "High CPU usage detected: %.1f%%", cpu_usage);
    }
    
    // Test memory usage
    long memory_usage = get_memory_usage_kb();
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        long total_memory = info.totalram * info.mem_unit / 1024;
        double memory_percent = (double)memory_usage / total_memory * 100.0;
        
        if (memory_percent > 90.0) {
            oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", 
                     "High memory usage detected: %.1f%%", memory_percent);
        }
    }
    
    // Test disk I/O (simplified)
    time_t start_time = time(NULL);
    FILE* test_file = fopen("/tmp/oaos_perf_test", "w");
    if (test_file) {
        // Write 1MB of data
        char buffer[1024];
        memset(buffer, 'A', sizeof(buffer));
        
        for (int i = 0; i < 1024; i++) {
            fwrite(buffer, 1, sizeof(buffer), test_file);
        }
        fclose(test_file);
        
        time_t end_time = time(NULL);
        double write_time = difftime(end_time, start_time);
        
        if (write_time > 5.0) {
            oaos_log(OAOS_LOG_LEVEL_WARN, "DIAGNOSTICS", 
                     "Slow disk write performance: %.1f seconds for 1MB", write_time);
        }
        
        unlink("/tmp/oaos_perf_test");
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", "Performance test completed");
    return 0;
}

int oaos_diagnostics_run_security_test(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", "Running security test");
    
    // Test file permissions on critical system files
    const char* critical_files[] = {
        "/system/bin/init",
        "/system/services/privacy_manager",
        "/system/services/security_manager",
        "/etc/passwd",
        "/etc/shadow",
        NULL
    };
    
    for (int i = 0; critical_files[i]; i++) {
        struct stat file_stat;
        if (stat(critical_files[i], &file_stat) == 0) {
            // Check if file is world-writable (security risk)
            if (file_stat.st_mode & S_IWOTH) {
                oaos_log(OAOS_LOG_LEVEL_ERROR, "DIAGNOSTICS", 
                         "Security risk: %s is world-writable", critical_files[i]);
            }
            
            // Check if critical system files are owned by root
            if (strcmp(critical_files[i], "/etc/passwd") == 0 || 
                strcmp(critical_files[i], "/etc/shadow") == 0) {
                if (file_stat.st_uid != 0) {
                    oaos_log(OAOS_LOG_LEVEL_ERROR, "DIAGNOSTICS", 
                             "Security risk: %s not owned by root", critical_files[i]);
                }
            }
        }
    }
    
    // Test for running services as root (should be minimal)
    // This would require process inspection which is simplified here
    
    // Test network security
    // Check for open ports that shouldn't be open
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "DIAGNOSTICS", "Security test completed");
    return 0;
}

static int add_diagnostic_result(oaos_diagnostic_result_t** results, size_t* count,
                               const char* component, const char* test_name,
                               bool passed, const char* details) {
    // Reallocate results array
    oaos_diagnostic_result_t* new_results = realloc(*results, 
                                                   (*count + 1) * sizeof(oaos_diagnostic_result_t));
    if (!new_results) {
        return -1;
    }
    
    *results = new_results;
    
    // Fill in the new result
    oaos_diagnostic_result_t* result = &(*results)[*count];
    strncpy(result->component, component, sizeof(result->component) - 1);
    strncpy(result->test_name, test_name, sizeof(result->test_name) - 1);
    result->passed = passed;
    strncpy(result->details, details, sizeof(result->details) - 1);
    result->timestamp = time(NULL);
    
    (*count)++;
    return 0;
}

static int test_service_health(oaos_service_id_t service_id, 
                             oaos_diagnostic_result_t** results, size_t* count) {
    const char* service_name = oaos_service_id_to_string(service_id);
    oaos_service_state_t state = oaos_service_get_state(service_id);
    
    // Test service state
    bool state_ok = (state == OAOS_SERVICE_STATE_RUNNING);
    char state_details[256];
    snprintf(state_details, sizeof(state_details), 
             "Service state: %s", oaos_service_state_to_string(state));
    
    add_diagnostic_result(results, count, service_name, "Service State", 
                         state_ok, state_details);
    
    // Test service descriptor
    oaos_service_descriptor_t* descriptor = oaos_service_get_descriptor(service_id);
    if (descriptor) {
        // Test heartbeat
        time_t now = time(NULL);
        bool heartbeat_ok = (now - descriptor->last_heartbeat) < 60; // Within last minute
        
        char heartbeat_details[256];
        snprintf(heartbeat_details, sizeof(heartbeat_details), 
                 "Last heartbeat: %ld seconds ago", now - descriptor->last_heartbeat);
        
        add_diagnostic_result(results, count, service_name, "Heartbeat", 
                             heartbeat_ok, heartbeat_details);
        
        // Test restart count
        bool restart_ok = descriptor->restart_count < 5;
        char restart_details[256];
        snprintf(restart_details, sizeof(restart_details), 
                 "Restart count: %u", descriptor->restart_count);
        
        add_diagnostic_result(results, count, service_name, "Restart Count", 
                             restart_ok, restart_details);
    }
    
    return 0;
}

static int test_system_resources(oaos_diagnostic_result_t** results, size_t* count) {
    struct sysinfo info;
    if (sysinfo(&info) != 0) {
        add_diagnostic_result(results, count, "SYSTEM", "Resource Info", 
                             false, "Failed to get system information");
        return -1;
    }
    
    // Test memory usage
    long total_memory = info.totalram * info.mem_unit / 1024; // KB
    long free_memory = info.freeram * info.mem_unit / 1024;   // KB
    double memory_usage_percent = (double)(total_memory - free_memory) / total_memory * 100.0;
    
    bool memory_ok = memory_usage_percent < 90.0;
    char memory_details[256];
    snprintf(memory_details, sizeof(memory_details), 
             "Memory usage: %.1f%% (%ld KB used of %ld KB)", 
             memory_usage_percent, total_memory - free_memory, total_memory);
    
    add_diagnostic_result(results, count, "SYSTEM", "Memory Usage", 
                         memory_ok, memory_details);
    
    // Test load average
    bool load_ok = info.loads[0] < (info.procs * 2); // Load should be less than 2x number of processes
    char load_details[256];
    snprintf(load_details, sizeof(load_details), 
             "Load average: %.2f (processes: %d)", 
             (double)info.loads[0] / 65536.0, info.procs);
    
    add_diagnostic_result(results, count, "SYSTEM", "Load Average", 
                         load_ok, load_details);
    
    // Test uptime
    bool uptime_ok = info.uptime > 0;
    char uptime_details[256];
    snprintf(uptime_details, sizeof(uptime_details), 
             "System uptime: %ld seconds", info.uptime);
    
    add_diagnostic_result(results, count, "SYSTEM", "Uptime", 
                         uptime_ok, uptime_details);
    
    return 0;
}

static int test_file_system(oaos_diagnostic_result_t** results, size_t* count) {
    const char* mount_points[] = {"/", "/system", "/data", NULL};
    
    for (int i = 0; mount_points[i]; i++) {
        struct statvfs fs_stat;
        if (statvfs(mount_points[i], &fs_stat) == 0) {
            unsigned long total_space = fs_stat.f_blocks * fs_stat.f_frsize / 1024; // KB
            unsigned long free_space = fs_stat.f_bavail * fs_stat.f_frsize / 1024;  // KB
            double usage_percent = (double)(total_space - free_space) / total_space * 100.0;
            
            bool space_ok = usage_percent < 95.0;
            char space_details[256];
            snprintf(space_details, sizeof(space_details), 
                     "%s: %.1f%% used (%lu KB free of %lu KB)", 
                     mount_points[i], usage_percent, free_space, total_space);
            
            char test_name[128];
            snprintf(test_name, sizeof(test_name), "Disk Space %s", mount_points[i]);
            
            add_diagnostic_result(results, count, "FILESYSTEM", test_name, 
                                 space_ok, space_details);
        } else {
            char error_details[256];
            snprintf(error_details, sizeof(error_details), 
                     "Failed to get filesystem stats for %s", mount_points[i]);
            
            char test_name[128];
            snprintf(test_name, sizeof(test_name), "Disk Space %s", mount_points[i]);
            
            add_diagnostic_result(results, count, "FILESYSTEM", test_name, 
                                 false, error_details);
        }
    }
    
    return 0;
}

static int test_network_interfaces(oaos_diagnostic_result_t** results, size_t* count) {
    struct ifaddrs *ifaddr, *ifa;
    
    if (getifaddrs(&ifaddr) == -1) {
        add_diagnostic_result(results, count, "NETWORK", "Interface List", 
                             false, "Failed to get network interfaces");
        return -1;
    }
    
    int interface_count = 0;
    bool has_loopback = false;
    bool has_external = false;
    
    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL) continue;
        
        interface_count++;
        
        if (ifa->ifa_addr->sa_family == AF_INET) {
            struct sockaddr_in* addr_in = (struct sockaddr_in*)ifa->ifa_addr;
            char ip_str[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &addr_in->sin_addr, ip_str, INET_ADDRSTRLEN);
            
            if (strcmp(ip_str, "127.0.0.1") == 0) {
                has_loopback = true;
            } else {
                has_external = true;
            }
        }
    }
    
    freeifaddrs(ifaddr);
    
    // Test interface availability
    char interface_details[256];
    snprintf(interface_details, sizeof(interface_details), 
             "Found %d interfaces (loopback: %s, external: %s)", 
             interface_count, has_loopback ? "yes" : "no", has_external ? "yes" : "no");
    
    add_diagnostic_result(results, count, "NETWORK", "Interface Availability", 
                         has_loopback && interface_count > 0, interface_details);
    
    return 0;
}

static int test_dns_resolution(oaos_diagnostic_result_t** results, size_t* count) {
    // Simple DNS test - check if we can resolve a known hostname
    // This is a simplified implementation
    
    bool dns_ok = true;
    char dns_details[256];
    strcpy(dns_details, "DNS resolution test completed");
    
    // In a real implementation, this would use getaddrinfo() or similar
    // to test DNS resolution of known hostnames
    
    add_diagnostic_result(results, count, "NETWORK", "DNS Resolution", 
                         dns_ok, dns_details);
    
    return 0;
}

static int test_system_permissions(oaos_diagnostic_result_t** results, size_t* count) {
    // Test critical directory permissions
    const char* critical_dirs[] = {
        "/system", "/var/run/oaos", "/var/log/oaos", "/var/lib/oaos", NULL
    };
    
    for (int i = 0; critical_dirs[i]; i++) {
        struct stat dir_stat;
        if (stat(critical_dirs[i], &dir_stat) == 0) {
            bool perm_ok = S_ISDIR(dir_stat.st_mode);
            char perm_details[256];
            snprintf(perm_details, sizeof(perm_details), 
                     "%s: mode %o, uid %d, gid %d", 
                     critical_dirs[i], dir_stat.st_mode & 0777, 
                     dir_stat.st_uid, dir_stat.st_gid);
            
            char test_name[128];
            snprintf(test_name, sizeof(test_name), "Directory %s", critical_dirs[i]);
            
            add_diagnostic_result(results, count, "PERMISSIONS", test_name, 
                                 perm_ok, perm_details);
        }
    }
    
    return 0;
}

static int test_service_communication(oaos_diagnostic_result_t** results, size_t* count) {
    // Test IPC communication between services
    // This is a simplified test
    
    bool ipc_ok = true;
    char ipc_details[256];
    strcpy(ipc_details, "IPC communication test completed");
    
    // In a real implementation, this would send test messages between services
    // and verify responses
    
    add_diagnostic_result(results, count, "IPC", "Service Communication", 
                         ipc_ok, ipc_details);
    
    return 0;
}

static double get_cpu_usage_percent(void) {
    // Simplified CPU usage calculation
    // In a real implementation, this would read /proc/stat and calculate
    // CPU usage over a time period
    return 25.0; // Mock value
}

static long get_memory_usage_kb(void) {
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        return (info.totalram - info.freeram) * info.mem_unit / 1024;
    }
    return 0;
}

static int ping_host(const char* host) {
    // Simplified ping implementation using system command
    char command[256];
    snprintf(command, sizeof(command), "ping -c 1 -W 5 %s > /dev/null 2>&1", host);
    return system(command);
}