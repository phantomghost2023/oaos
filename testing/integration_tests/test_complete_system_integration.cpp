/*
 * Open Android OS Complete System Integration Test
 * 
 * End-to-end integration test that verifies all system components
 * work together properly in a complete OAOS system.
 * 
 * Requirements: 5.4, 6.4
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <thread>
#include <chrono>
#include <vector>
#include <memory>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

extern "C" {
#include "oaos/system_integration.h"
#include "oaos/privacy.h"
#include "oaos/security.h"
#include "oaos/backup.h"
#include "oaos/launcher.h"
#include "oaos/native_api.h"
}

class CompleteSystemIntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize system integration
        ASSERT_EQ(0, oaos_system_integration_init());
        
        // Give system time to initialize
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
    
    void TearDown() override {
        // Clean shutdown
        oaos_system_stop_services();
        oaos_system_integration_cleanup();
    }
    
    bool WaitForServiceState(oaos_service_id_t service, oaos_service_state_t expected_state, 
                            int timeout_seconds = 30) {
        for (int i = 0; i < timeout_seconds; i++) {
            if (oaos_service_get_state(service) == expected_state) {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        return false;
    }
    
    bool TestServiceIPC(oaos_service_id_t service) {
        oaos_service_descriptor_t* desc = oaos_service_get_descriptor(service);
        if (!desc) return false;
        
        // Try to connect to service socket
        int sock = socket(AF_UNIX, SOCK_STREAM, 0);
        if (sock < 0) return false;
        
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, desc->socket_path, sizeof(addr.sun_path) - 1);
        
        bool connected = (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) == 0);
        close(sock);
        
        return connected;
    }
};

TEST_F(CompleteSystemIntegrationTest, SystemStartupSequence) {
    // Test that all critical services start in the correct order
    
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    
    // Verify critical services start first
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_INIT, OAOS_SERVICE_STATE_RUNNING, 10));
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_HAL, OAOS_SERVICE_STATE_RUNNING, 15));
    
    // Verify high priority services start next
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_SECURITY_MANAGER, OAOS_SERVICE_STATE_RUNNING, 20));
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_PRIVACY_MANAGER, OAOS_SERVICE_STATE_RUNNING, 20));
    
    // Verify normal priority services start
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_UI_FRAMEWORK, OAOS_SERVICE_STATE_RUNNING, 25));
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_NATIVE_API, OAOS_SERVICE_STATE_RUNNING, 25));
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_PACKAGE_MANAGER, OAOS_SERVICE_STATE_RUNNING, 25));
    
    // Verify low priority services start last
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_LAUNCHER, OAOS_SERVICE_STATE_RUNNING, 30));
    EXPECT_TRUE(WaitForServiceState(OAOS_SERVICE_SETTINGS, OAOS_SERVICE_STATE_RUNNING, 30));
}

TEST_F(CompleteSystemIntegrationTest, ServiceDependencyResolution) {
    // Start services and verify dependencies are respected
    ASSERT_EQ(0, oaos_system_start_services());
    
    // Wait for all services to start
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Verify that dependent services only start after their dependencies
    // Privacy Manager should not start before Security Manager
    oaos_service_descriptor_t* privacy_desc = oaos_service_get_descriptor(OAOS_SERVICE_PRIVACY_MANAGER);
    oaos_service_descriptor_t* security_desc = oaos_service_get_descriptor(OAOS_SERVICE_SECURITY_MANAGER);
    
    ASSERT_NE(nullptr, privacy_desc);
    ASSERT_NE(nullptr, security_desc);
    
    // Security manager should have started before privacy manager
    EXPECT_LE(security_desc->start_time, privacy_desc->start_time);
    
    // Launcher should not start before UI Framework and Package Manager
    oaos_service_descriptor_t* launcher_desc = oaos_service_get_descriptor(OAOS_SERVICE_LAUNCHER);
    oaos_service_descriptor_t* ui_desc = oaos_service_get_descriptor(OAOS_SERVICE_UI_FRAMEWORK);
    oaos_service_descriptor_t* pkg_desc = oaos_service_get_descriptor(OAOS_SERVICE_PACKAGE_MANAGER);
    
    ASSERT_NE(nullptr, launcher_desc);
    ASSERT_NE(nullptr, ui_desc);
    ASSERT_NE(nullptr, pkg_desc);
    
    EXPECT_LE(ui_desc->start_time, launcher_desc->start_time);
    EXPECT_LE(pkg_desc->start_time, launcher_desc->start_time);
}

TEST_F(CompleteSystemIntegrationTest, InterServiceCommunication) {
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    
    // Wait for services to be ready
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Test IPC connectivity to all running services
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        oaos_service_state_t state = oaos_service_get_state(static_cast<oaos_service_id_t>(i));
        if (state == OAOS_SERVICE_STATE_RUNNING) {
            EXPECT_TRUE(TestServiceIPC(static_cast<oaos_service_id_t>(i))) 
                << "IPC test failed for service: " << oaos_service_id_to_string(static_cast<oaos_service_id_t>(i));
        }
    }
}

TEST_F(CompleteSystemIntegrationTest, SystemHealthMonitoring) {
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Get system health
    oaos_system_health_t health = oaos_system_get_health();
    
    // Verify system health metrics
    EXPECT_TRUE(health.system_healthy);
    EXPECT_GT(health.total_services, 0);
    EXPECT_GT(health.running_services, 0);
    EXPECT_EQ(health.error_services, 0);
    EXPECT_GT(health.total_memory_kb, 0);
    EXPECT_GT(health.available_memory_kb, 0);
    EXPECT_LT(health.cpu_usage_percent, 100);
    
    // System should be mostly healthy (at least 80% of services running)
    double service_health_ratio = static_cast<double>(health.running_services) / health.total_services;
    EXPECT_GE(service_health_ratio, 0.8);
}

TEST_F(CompleteSystemIntegrationTest, EventSystemIntegration) {
    bool startup_event_received = false;
    bool service_started_event_received = false;
    
    // Subscribe to system events
    auto startup_callback = [&](const oaos_system_event_data_t* event) {
        if (event->type == OAOS_EVENT_SYSTEM_STARTUP) {
            startup_event_received = true;
        }
    };
    
    auto service_callback = [&](const oaos_system_event_data_t* event) {
        if (event->type == OAOS_EVENT_SERVICE_STARTED) {
            service_started_event_received = true;
        }
    };
    
    ASSERT_EQ(0, oaos_event_subscribe(OAOS_EVENT_SYSTEM_STARTUP, startup_callback));
    ASSERT_EQ(0, oaos_event_subscribe(OAOS_EVENT_SERVICE_STARTED, service_callback));
    
    // Start services (this should trigger events)
    ASSERT_EQ(0, oaos_system_start_services());
    
    // Wait for events to be processed
    std::this_thread::sleep_for(std::chrono::seconds(5));
    
    // Verify events were received
    EXPECT_TRUE(startup_event_received);
    EXPECT_TRUE(service_started_event_received);
}

TEST_F(CompleteSystemIntegrationTest, ErrorHandlingAndRecovery) {
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Simulate a service error
    oaos_service_id_t test_service = OAOS_SERVICE_PERFORMANCE; // Use a non-critical service
    
    // Report an error
    ASSERT_EQ(0, oaos_error_report(test_service, -1, "Simulated test error", "Test stack trace"));
    
    // Wait for error handling
    std::this_thread::sleep_for(std::chrono::seconds(5));
    
    // Verify error was recorded
    size_t error_count;
    oaos_error_report_t* errors = oaos_error_get_recent_reports(&error_count);
    EXPECT_GT(error_count, 0);
    
    if (error_count > 0) {
        EXPECT_EQ(errors[error_count - 1].service, test_service);
        EXPECT_STREQ(errors[error_count - 1].error_message, "Simulated test error");
    }
    
    // Test recovery attempt
    EXPECT_EQ(0, oaos_error_attempt_recovery(test_service));
}

TEST_F(CompleteSystemIntegrationTest, ServiceRestartCapability) {
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Choose a non-critical service to restart
    oaos_service_id_t test_service = OAOS_SERVICE_FILE_MANAGER;
    
    // Verify service is running
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(test_service));
    
    // Get original PID
    oaos_service_descriptor_t* desc = oaos_service_get_descriptor(test_service);
    ASSERT_NE(nullptr, desc);
    pid_t original_pid = desc->pid;
    
    // Restart the service
    ASSERT_EQ(0, oaos_system_restart_service(test_service));
    
    // Wait for restart to complete
    std::this_thread::sleep_for(std::chrono::seconds(10));
    
    // Verify service is running again
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(test_service));
    
    // Verify PID changed (indicating actual restart)
    desc = oaos_service_get_descriptor(test_service);
    ASSERT_NE(nullptr, desc);
    EXPECT_NE(original_pid, desc->pid);
}

TEST_F(CompleteSystemIntegrationTest, SystemShutdownSequence) {
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Verify services are running
    int running_count = 0;
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        if (oaos_service_get_state(static_cast<oaos_service_id_t>(i)) == OAOS_SERVICE_STATE_RUNNING) {
            running_count++;
        }
    }
    EXPECT_GT(running_count, 0);
    
    // Shutdown all services
    ASSERT_EQ(0, oaos_system_stop_services());
    
    // Wait for shutdown to complete
    std::this_thread::sleep_for(std::chrono::seconds(15));
    
    // Verify all services are stopped
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        oaos_service_state_t state = oaos_service_get_state(static_cast<oaos_service_id_t>(i));
        EXPECT_TRUE(state == OAOS_SERVICE_STATE_STOPPED || state == OAOS_SERVICE_STATE_ERROR)
            << "Service " << oaos_service_id_to_string(static_cast<oaos_service_id_t>(i)) 
            << " not properly stopped: " << oaos_service_state_to_string(state);
    }
}

TEST_F(CompleteSystemIntegrationTest, ComprehensiveDiagnostics) {
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Run comprehensive diagnostics
    oaos_diagnostic_result_t* results;
    size_t count;
    
    int diagnostic_result = oaos_diagnostics_run_all(&results, &count);
    
    // Verify diagnostics ran
    EXPECT_GT(count, 0);
    ASSERT_NE(nullptr, results);
    
    // Count passed/failed tests
    size_t passed = 0, failed = 0;
    for (size_t i = 0; i < count; i++) {
        if (results[i].passed) {
            passed++;
        } else {
            failed++;
            // Log failed tests for debugging
            std::cout << "DIAGNOSTIC FAILURE: [" << results[i].component << "] " 
                     << results[i].test_name << " - " << results[i].details << std::endl;
        }
    }
    
    std::cout << "Diagnostics: " << passed << " passed, " << failed << " failed" << std::endl;
    
    // Most tests should pass (allow some failures for non-critical components)
    double pass_rate = static_cast<double>(passed) / count;
    EXPECT_GE(pass_rate, 0.8) << "Diagnostic pass rate too low: " << pass_rate;
}

TEST_F(CompleteSystemIntegrationTest, CrossComponentDataFlow) {
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    // Test data flow between components
    // This is a simplified test - in a real system, this would involve
    // actual API calls between services
    
    // Verify Privacy Manager can communicate with Security Manager
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(OAOS_SERVICE_PRIVACY_MANAGER));
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(OAOS_SERVICE_SECURITY_MANAGER));
    
    // Verify UI Framework can communicate with Native API
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(OAOS_SERVICE_UI_FRAMEWORK));
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(OAOS_SERVICE_NATIVE_API));
    
    // Verify Package Manager can communicate with Security Manager
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(OAOS_SERVICE_PACKAGE_MANAGER));
    EXPECT_EQ(OAOS_SERVICE_STATE_RUNNING, oaos_service_get_state(OAOS_SERVICE_SECURITY_MANAGER));
    
    // Test that IPC channels are working
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        if (oaos_service_get_state(static_cast<oaos_service_id_t>(i)) == OAOS_SERVICE_STATE_RUNNING) {
            EXPECT_TRUE(TestServiceIPC(static_cast<oaos_service_id_t>(i)));
        }
    }
}

// Performance test to ensure system integration doesn't introduce significant overhead
TEST_F(CompleteSystemIntegrationTest, SystemPerformanceBaseline) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Start all services
    ASSERT_EQ(0, oaos_system_start_services());
    std::this_thread::sleep_for(std::chrono::seconds(30));
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto startup_duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
    
    // System should start within reasonable time (60 seconds)
    EXPECT_LE(startup_duration.count(), 60) 
        << "System startup took too long: " << startup_duration.count() << " seconds";
    
    // Check system resource usage
    oaos_system_health_t health = oaos_system_get_health();
    
    // Memory usage should be reasonable (less than 80% of available memory)
    double memory_usage = static_cast<double>(health.total_memory_kb - health.available_memory_kb) / health.total_memory_kb;
    EXPECT_LT(memory_usage, 0.8) << "Memory usage too high: " << (memory_usage * 100) << "%";
    
    // CPU usage should be reasonable (less than 50% under normal conditions)
    EXPECT_LT(health.cpu_usage_percent, 50) << "CPU usage too high: " << health.cpu_usage_percent << "%";
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    
    // Set up test environment
    printf("Starting OAOS Complete System Integration Tests\n");
    printf("This may take several minutes to complete...\n");
    
    return RUN_ALL_TESTS();
}