/*
 * Open Android OS System Diagnostics
 * 
 * Comprehensive system diagnostics and health monitoring
 * for all OAOS components and services.
 * 
 * Requirements: 5.4, 6.4
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <errno.h>
#include <time.h>
#include <dirent.h>
#include <fcntl.h>

#include "oaos/system_integration.h"

#define MAX_DIAGNOSTIC_TESTS 100
#define CONNECTIVITY_TEST_TIMEOUT 10
#define PERFORMANCE_TEST_DURATION 5

// Global diagnostics state
static oaos_diagnostic_result_t g_diagnostic_results[MAX_DIAGNOSTIC_TESTS];
static size_t g_diagnostic_count = 0;

// Helper functions
static void add_diagnostic_result(const char* component, const char* test_name, 
                                 bool passed, const char* details);
static bool test_file_exists(const char* path);
static bool test_directory_exists(const char* path);
static bool test_socket_connectivity(const char* socket_path);
static double get_cpu_usage(void);
static void get_memory_info(uint64_t* total, uint64_t* available);
static void get_disk_info(const char* path, uint64_t* total, uint64_t* available);

int oaos_diagnostics_run_all(oaos_diagnostic_result_t** results, size_t* count) {
    g_diagnostic_count = 0;
    
    printf("Running comprehensive OAOS system diagnostics...\n");
    
    // Test system directories
    add_diagnostic_result("SYSTEM", "System directories", 
                         test_directory_exists("/var/run/oaos") &&
                         test_directory_exists("/var/log/oaos") &&
                         test_directory_exists("/var/lib/oaos"),
                         "Essential system directories");
    
    // Test system files
    add_diagnostic_result("SYSTEM", "System configuration",
                         test_file_exists("/etc/oaos/system.conf"),
                         "System configuration file");
    
    // Test all services
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        oaos_service_descriptor_t* service = oaos_service_get_descriptor(i);
        if (service) {
            // Test service state
            bool service_healthy = (service->state == OAOS_SERVICE_STATE_RUNNING);
            char details[256];
            snprintf(details, sizeof(details), "State: %s, PID: %d", 
                    oaos_service_state_to_string(service->state), service->pid);
            
            add_diagnostic_result("SERVICE", service->name, service_healthy, details);
            
            // Test service socket if running
            if (service->state == OAOS_SERVICE_STATE_RUNNING) {
                bool socket_ok = test_socket_connectivity(service->socket_path);
                snprintf(details, sizeof(details), "Socket: %s", service->socket_path);
                add_diagnostic_result("IPC", service->name, socket_ok, details);
            }
        }
    }
    
    // Test system resources
    uint64_t total_mem, avail_mem;
    get_memory_info(&total_mem, &avail_mem);
    double memory_usage = ((double)(total_mem - avail_mem) / total_mem) * 100.0;
    bool memory_ok = memory_usage < 90.0; // Less than 90% used
    
    char mem_details[256];
    snprintf(mem_details, sizeof(mem_details), 
             "Usage: %.1f%% (%lu MB / %lu MB)", 
             memory_usage, (total_mem - avail_mem) / 1024, total_mem / 1024);
    add_diagnostic_result("RESOURCES", "Memory usage", memory_ok, mem_details);
    
    // Test disk space
    uint64_t total_disk, avail_disk;
    get_disk_info("/", &total_disk, &avail_disk);
    double disk_usage = ((double)(total_disk - avail_disk) / total_disk) * 100.0;
    bool disk_ok = disk_usage < 95.0; // Less than 95% used
    
    char disk_details[256];
    snprintf(disk_details, sizeof(disk_details), 
             "Usage: %.1f%% (%lu GB / %lu GB)", 
             disk_usage, (total_disk - avail_disk) / (1024*1024), total_disk / (1024*1024));
    add_diagnostic_result("RESOURCES", "Disk space", disk_ok, disk_details);
    
    // Test CPU usage
    double cpu_usage = get_cpu_usage();
    bool cpu_ok = cpu_usage < 95.0; // Less than 95% used
    
    char cpu_details[256];
    snprintf(cpu_details, sizeof(cpu_details), "Usage: %.1f%%", cpu_usage);
    add_diagnostic_result("RESOURCES", "CPU usage", cpu_ok, cpu_details);
    
    // Run specialized tests
    oaos_diagnostics_run_connectivity_test();
    oaos_diagnostics_run_performance_test();
    oaos_diagnostics_run_security_test();
    
    // Return results
    *results = g_diagnostic_results;
    *count = g_diagnostic_count;
    
    // Count passed/failed tests
    size_t passed = 0, failed = 0;
    for (size_t i = 0; i < g_diagnostic_count; i++) {
        if (g_diagnostic_results[i].passed) {
            passed++;
        } else {
            failed++;
        }
    }
    
    printf("Diagnostics complete: %zu passed, %zu failed\n", passed, failed);
    
    return (failed == 0) ? 0 : -1;
}

int oaos_diagnostics_run_service(oaos_service_id_t service, 
                                oaos_diagnostic_result_t** results, size_t* count) {
    g_diagnostic_count = 0;
    
    oaos_service_descriptor_t* desc = oaos_service_get_descriptor(service);
    if (!desc) {
        add_diagnostic_result("SERVICE", "Invalid service", false, "Service not found");
        *results = g_diagnostic_results;
        *count = g_diagnostic_count;
        return -1;
    }
    
    printf("Running diagnostics for service: %s\n", desc->name);
    
    // Test service state
    bool service_running = (desc->state == OAOS_SERVICE_STATE_RUNNING);
    char state_details[256];
    snprintf(state_details, sizeof(state_details), 
             "State: %s, PID: %d, Uptime: %ld seconds", 
             oaos_service_state_to_string(desc->state), 
             desc->pid, 
             time(NULL) - desc->start_time);
    
    add_diagnostic_result("SERVICE", "Service state", service_running, state_details);
    
    // Test service socket
    if (service_running) {
        bool socket_ok = test_socket_connectivity(desc->socket_path);
        add_diagnostic_result("IPC", "Socket connectivity", socket_ok, desc->socket_path);
    }
    
    // Test service dependencies
    bool deps_ok = true;
    char dep_details[512] = "Dependencies: ";
    
    for (size_t i = 0; i < desc->dependency_count; i++) {
        oaos_service_id_t dep_id = oaos_service_string_to_id(desc->dependencies[i]);
        if (dep_id != OAOS_SERVICE_COUNT) {
            oaos_service_state_t dep_state = oaos_service_get_state(dep_id);
            if (dep_state != OAOS_SERVICE_STATE_RUNNING) {
                deps_ok = false;
            }
            
            strncat(dep_details, desc->dependencies[i], sizeof(dep_details) - strlen(dep_details) - 1);
            strncat(dep_details, "(", sizeof(dep_details) - strlen(dep_details) - 1);
            strncat(dep_details, oaos_service_state_to_string(dep_state), sizeof(dep_details) - strlen(dep_details) - 1);
            strncat(dep_details, ") ", sizeof(dep_details) - strlen(dep_details) - 1);
        }
    }
    
    add_diagnostic_result("DEPENDENCIES", "Service dependencies", deps_ok, dep_details);
    
    // Test service-specific functionality based on service type
    switch (service) {
        case OAOS_SERVICE_PRIVACY_MANAGER:
            // Test privacy database
            add_diagnostic_result("PRIVACY", "Privacy database", 
                                 test_file_exists("/var/lib/oaos/privacy.db"),
                                 "Privacy permissions database");
            break;
            
        case OAOS_SERVICE_SECURITY_MANAGER:
            // Test security policies
            add_diagnostic_result("SECURITY", "Security policies", 
                                 test_directory_exists("/etc/oaos/security"),
                                 "SELinux security policies");
            break;
            
        case OAOS_SERVICE_UI_FRAMEWORK:
            // Test graphics capabilities
            add_diagnostic_result("GRAPHICS", "Display server", 
                                 test_socket_connectivity("/tmp/.X11-unix/X0"),
                                 "X11 display server connection");
            break;
            
        case OAOS_SERVICE_PACKAGE_MANAGER:
            // Test package database
            add_diagnostic_result("PACKAGES", "Package database", 
                                 test_file_exists("/var/lib/oaos/packages.db"),
                                 "Installed packages database");
            break;
            
        default:
            // Generic service test
            add_diagnostic_result("GENERIC", "Service responsive", 
                                 service_running, "Basic service health check");
            break;
    }
    
    *results = g_diagnostic_results;
    *count = g_diagnostic_count;
    
    return 0;
}

int oaos_diagnostics_run_connectivity_test(void) {
    printf("Running connectivity diagnostics...\n");
    
    // Test loopback interface
    bool loopback_ok = (system("ping -c 1 -W 1 127.0.0.1 >/dev/null 2>&1") == 0);
    add_diagnostic_result("NETWORK", "Loopback interface", loopback_ok, "127.0.0.1 ping test");
    
    // Test DNS resolution
    bool dns_ok = (system("nslookup google.com >/dev/null 2>&1") == 0);
    add_diagnostic_result("NETWORK", "DNS resolution", dns_ok, "DNS lookup test");
    
    // Test internet connectivity
    bool internet_ok = (system("ping -c 1 -W 5 8.8.8.8 >/dev/null 2>&1") == 0);
    add_diagnostic_result("NETWORK", "Internet connectivity", internet_ok, "External ping test");
    
    // Test network interfaces
    bool interfaces_ok = test_file_exists("/proc/net/dev");
    add_diagnostic_result("NETWORK", "Network interfaces", interfaces_ok, "Network device information");
    
    return 0;
}

int oaos_diagnostics_run_performance_test(void) {
    printf("Running performance diagnostics...\n");
    
    // CPU performance test
    clock_t start = clock();
    volatile long long sum = 0;
    for (long long i = 0; i < 100000000; i++) {
        sum += i;
    }
    clock_t end = clock();
    
    double cpu_time = ((double)(end - start)) / CLOCKS_PER_SEC;
    bool cpu_perf_ok = cpu_time < 5.0; // Should complete in under 5 seconds
    
    char cpu_details[256];
    snprintf(cpu_details, sizeof(cpu_details), "CPU test completed in %.2f seconds", cpu_time);
    add_diagnostic_result("PERFORMANCE", "CPU performance", cpu_perf_ok, cpu_details);
    
    // Memory allocation test
    start = clock();
    void* test_mem = malloc(100 * 1024 * 1024); // 100MB
    bool mem_alloc_ok = (test_mem != NULL);
    if (test_mem) {
        memset(test_mem, 0, 100 * 1024 * 1024);
        free(test_mem);
    }
    end = clock();
    
    double mem_time = ((double)(end - start)) / CLOCKS_PER_SEC;
    char mem_details[256];
    snprintf(mem_details, sizeof(mem_details), 
             "100MB allocation/write/free in %.2f seconds", mem_time);
    add_diagnostic_result("PERFORMANCE", "Memory performance", mem_alloc_ok, mem_details);
    
    // Disk I/O test
    start = clock();
    FILE* test_file = fopen("/tmp/oaos_perf_test", "w");
    bool disk_io_ok = (test_file != NULL);
    
    if (test_file) {
        char buffer[1024];
        memset(buffer, 'A', sizeof(buffer));
        
        for (int i = 0; i < 1000; i++) {
            fwrite(buffer, 1, sizeof(buffer), test_file);
        }
        fclose(test_file);
        unlink("/tmp/oaos_perf_test");
    }
    end = clock();
    
    double disk_time = ((double)(end - start)) / CLOCKS_PER_SEC;
    char disk_details[256];
    snprintf(disk_details, sizeof(disk_details), 
             "1MB disk write test in %.2f seconds", disk_time);
    add_diagnostic_result("PERFORMANCE", "Disk I/O performance", disk_io_ok, disk_details);
    
    return 0;
}

int oaos_diagnostics_run_security_test(void) {
    printf("Running security diagnostics...\n");
    
    // Test file permissions
    struct stat st;
    bool secure_perms = true;
    
    // Check critical system directories have proper permissions
    if (stat("/var/run/oaos", &st) == 0) {
        if ((st.st_mode & 0777) != 0755) {
            secure_perms = false;
        }
    }
    
    add_diagnostic_result("SECURITY", "File permissions", secure_perms, 
                         "System directory permissions check");
    
    // Test SELinux status (if available)
    bool selinux_ok = test_file_exists("/sys/fs/selinux/enforce");
    add_diagnostic_result("SECURITY", "SELinux", selinux_ok, "SELinux security framework");
    
    // Test for common security files
    bool security_files_ok = test_file_exists("/etc/passwd") && 
                            test_file_exists("/etc/shadow") &&
                            test_file_exists("/etc/group");
    add_diagnostic_result("SECURITY", "System security files", security_files_ok, 
                         "Essential security configuration files");
    
    // Test process isolation
    bool proc_isolation = test_directory_exists("/proc/self");
    add_diagnostic_result("SECURITY", "Process isolation", proc_isolation, 
                         "Process filesystem isolation");
    
    return 0;
}

// Helper function implementations
static void add_diagnostic_result(const char* component, const char* test_name, 
                                 bool passed, const char* details) {
    if (g_diagnostic_count >= MAX_DIAGNOSTIC_TESTS) {
        return;
    }
    
    oaos_diagnostic_result_t* result = &g_diagnostic_results[g_diagnostic_count];
    
    strncpy(result->component, component, sizeof(result->component) - 1);
    strncpy(result->test_name, test_name, sizeof(result->test_name) - 1);
    strncpy(result->details, details, sizeof(result->details) - 1);
    result->passed = passed;
    result->timestamp = time(NULL);
    
    g_diagnostic_count++;
    
    printf("  [%s] %s: %s - %s\n", 
           component, test_name, passed ? "PASS" : "FAIL", details);
}

static bool test_file_exists(const char* path) {
    return access(path, F_OK) == 0;
}

static bool test_directory_exists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0) && S_ISDIR(st.st_mode);
}

static bool test_socket_connectivity(const char* socket_path) {
    int sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock < 0) {
        return false;
    }
    
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);
    
    bool connected = (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) == 0);
    close(sock);
    
    return connected;
}

static double get_cpu_usage(void) {
    FILE* stat_file = fopen("/proc/stat", "r");
    if (!stat_file) {
        return 0.0;
    }
    
    long long user, nice, system, idle;
    fscanf(stat_file, "cpu %lld %lld %lld %lld", &user, &nice, &system, &idle);
    fclose(stat_file);
    
    long long total = user + nice + system + idle;
    long long used = user + nice + system;
    
    return total > 0 ? ((double)used / total) * 100.0 : 0.0;
}

static void get_memory_info(uint64_t* total, uint64_t* available) {
    *total = 0;
    *available = 0;
    
    FILE* meminfo = fopen("/proc/meminfo", "r");
    if (!meminfo) {
        return;
    }
    
    char line[256];
    while (fgets(line, sizeof(line), meminfo)) {
        if (strncmp(line, "MemTotal:", 9) == 0) {
            sscanf(line, "MemTotal: %lu kB", total);
        } else if (strncmp(line, "MemAvailable:", 13) == 0) {
            sscanf(line, "MemAvailable: %lu kB", available);
        }
    }
    
    fclose(meminfo);
}

static void get_disk_info(const char* path, uint64_t* total, uint64_t* available) {
    struct statvfs vfs;
    
    if (statvfs(path, &vfs) == 0) {
        *total = (vfs.f_blocks * vfs.f_frsize) / 1024; // Convert to KB
        *available = (vfs.f_bavail * vfs.f_frsize) / 1024; // Convert to KB
    } else {
        *total = 0;
        *available = 0;
    }
}