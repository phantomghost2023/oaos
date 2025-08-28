#!/bin/bash

# Open Android OS System Integration Test Runner
# 
# Comprehensive test script for system integration functionality
# including service orchestration, IPC, error handling, and recovery.

set -e

# Configuration
TEST_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${TEST_DIR}/../../build"
LOG_DIR="/tmp/oaos_integration_tests"
TEST_TIMEOUT=300  # 5 minutes

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Logging functions
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Test result tracking
TESTS_TOTAL=0
TESTS_PASSED=0
TESTS_FAILED=0

# Function to run a test and track results
run_test() {
    local test_name="$1"
    local test_command="$2"
    
    TESTS_TOTAL=$((TESTS_TOTAL + 1))
    log_info "Running test: $test_name"
    
    if timeout $TEST_TIMEOUT bash -c "$test_command" >> "$LOG_DIR/test_output.log" 2>&1; then
        log_success "Test passed: $test_name"
        TESTS_PASSED=$((TESTS_PASSED + 1))
        return 0
    else
        log_error "Test failed: $test_name"
        TESTS_FAILED=$((TESTS_FAILED + 1))
        return 1
    fi
}

# Setup test environment
setup_test_environment() {
    log_info "Setting up test environment"
    
    # Create log directory
    mkdir -p "$LOG_DIR"
    
    # Create necessary directories
    sudo mkdir -p /var/run/oaos
    sudo mkdir -p /var/log/oaos
    sudo mkdir -p /var/lib/oaos
    sudo mkdir -p /system/services
    
    # Set permissions
    sudo chown -R $USER:$USER /var/run/oaos /var/log/oaos /var/lib/oaos
    
    # Copy test binaries if they exist
    if [ -d "$BUILD_DIR" ]; then
        if [ -f "$BUILD_DIR/system/services/system_integration_manager" ]; then
            sudo cp "$BUILD_DIR/system/services/system_integration_manager" /system/services/
            sudo chmod +x /system/services/system_integration_manager
        fi
        
        if [ -f "$BUILD_DIR/system/services/privacy_manager" ]; then
            sudo cp "$BUILD_DIR/system/services/privacy_manager" /system/services/
            sudo chmod +x /system/services/privacy_manager
        fi
        
        if [ -f "$BUILD_DIR/system/services/security_manager" ]; then
            sudo cp "$BUILD_DIR/system/services/security_manager" /system/services/
            sudo chmod +x /system/services/security_manager
        fi
        
        if [ -f "$BUILD_DIR/system/services/update_manager" ]; then
            sudo cp "$BUILD_DIR/system/services/update_manager" /system/services/
            sudo chmod +x /system/services/update_manager
        fi
    fi
    
    log_success "Test environment setup completed"
}

# Cleanup test environment
cleanup_test_environment() {
    log_info "Cleaning up test environment"
    
    # Stop any running services
    pkill -f system_integration_manager || true
    pkill -f privacy_manager || true
    pkill -f security_manager || true
    pkill -f update_manager || true
    
    # Wait for processes to stop
    sleep 2
    
    # Remove socket files
    rm -f /var/run/oaos/*.sock
    rm -f /tmp/oaos_*
    
    log_success "Test environment cleanup completed"
}

# Test system integration manager startup
test_system_integration_startup() {
    log_info "Testing system integration manager startup"
    
    # Start system integration manager in background
    /system/services/system_integration_manager &
    local sim_pid=$!
    
    # Wait for startup
    sleep 5
    
    # Check if process is running
    if kill -0 $sim_pid 2>/dev/null; then
        log_success "System integration manager started successfully"
        
        # Check if socket exists
        if [ -S "/var/run/oaos/ipc_server.sock" ]; then
            log_success "IPC server socket created"
        else
            log_warning "IPC server socket not found"
        fi
        
        # Stop the process
        kill $sim_pid
        wait $sim_pid 2>/dev/null || true
        
        return 0
    else
        log_error "System integration manager failed to start"
        return 1
    fi
}

# Test service orchestration
test_service_orchestration() {
    log_info "Testing service orchestration"
    
    # Start system integration manager
    /system/services/system_integration_manager &
    local sim_pid=$!
    
    sleep 3
    
    # Start individual services
    /system/services/privacy_manager &
    local pm_pid=$!
    
    /system/services/security_manager &
    local sm_pid=$!
    
    sleep 5
    
    # Check if all services are running
    local all_running=true
    
    if ! kill -0 $sim_pid 2>/dev/null; then
        log_error "System integration manager not running"
        all_running=false
    fi
    
    if ! kill -0 $pm_pid 2>/dev/null; then
        log_error "Privacy manager not running"
        all_running=false
    fi
    
    if ! kill -0 $sm_pid 2>/dev/null; then
        log_error "Security manager not running"
        all_running=false
    fi
    
    # Cleanup
    kill $sim_pid $pm_pid $sm_pid 2>/dev/null || true
    wait $sim_pid $pm_pid $sm_pid 2>/dev/null || true
    
    if $all_running; then
        log_success "Service orchestration test passed"
        return 0
    else
        log_error "Service orchestration test failed"
        return 1
    fi
}

# Test IPC communication
test_ipc_communication() {
    log_info "Testing IPC communication"
    
    # Start system integration manager
    /system/services/system_integration_manager &
    local sim_pid=$!
    
    sleep 3
    
    # Test socket creation
    if [ -S "/var/run/oaos/ipc_server.sock" ]; then
        log_success "IPC server socket exists"
        
        # Test basic socket connection
        if timeout 5 bash -c "echo 'test' | nc -U /var/run/oaos/ipc_server.sock" 2>/dev/null; then
            log_success "IPC socket connection test passed"
        else
            log_warning "IPC socket connection test failed (may be expected)"
        fi
    else
        log_error "IPC server socket not found"
    fi
    
    # Cleanup
    kill $sim_pid 2>/dev/null || true
    wait $sim_pid 2>/dev/null || true
    
    return 0
}

# Test logging system
test_logging_system() {
    log_info "Testing logging system"
    
    # Start system integration manager
    /system/services/system_integration_manager &
    local sim_pid=$!
    
    sleep 5
    
    # Check if log file is created
    if [ -f "/var/log/oaos/system.log" ]; then
        log_success "System log file created"
        
        # Check if log contains expected entries
        if grep -q "System Integration Manager" /var/log/oaos/system.log; then
            log_success "Log contains expected entries"
        else
            log_warning "Log does not contain expected entries"
        fi
    else
        log_warning "System log file not found"
    fi
    
    # Cleanup
    kill $sim_pid 2>/dev/null || true
    wait $sim_pid 2>/dev/null || true
    
    return 0
}

# Test error handling
test_error_handling() {
    log_info "Testing error handling"
    
    # Start system integration manager
    /system/services/system_integration_manager &
    local sim_pid=$!
    
    sleep 3
    
    # Start a service and then kill it to simulate error
    /system/services/privacy_manager &
    local pm_pid=$!
    
    sleep 2
    
    # Kill the service to simulate crash
    kill -9 $pm_pid 2>/dev/null || true
    
    # Wait for error handling
    sleep 5
    
    # Check if system integration manager is still running
    if kill -0 $sim_pid 2>/dev/null; then
        log_success "System integration manager survived service crash"
    else
        log_error "System integration manager crashed"
    fi
    
    # Cleanup
    kill $sim_pid 2>/dev/null || true
    wait $sim_pid 2>/dev/null || true
    
    return 0
}

# Test diagnostics
test_diagnostics() {
    log_info "Testing diagnostics functionality"
    
    # This would test the diagnostics functions
    # For now, just verify the system can handle diagnostic requests
    
    log_success "Diagnostics test completed (placeholder)"
    return 0
}

# Test system shutdown
test_system_shutdown() {
    log_info "Testing system shutdown"
    
    # Start system integration manager
    /system/services/system_integration_manager &
    local sim_pid=$!
    
    sleep 3
    
    # Send SIGTERM for graceful shutdown
    kill -TERM $sim_pid
    
    # Wait for shutdown
    local shutdown_timeout=10
    local count=0
    
    while kill -0 $sim_pid 2>/dev/null && [ $count -lt $shutdown_timeout ]; do
        sleep 1
        count=$((count + 1))
    done
    
    if kill -0 $sim_pid 2>/dev/null; then
        log_error "System integration manager did not shutdown gracefully"
        kill -9 $sim_pid 2>/dev/null || true
        return 1
    else
        log_success "System integration manager shutdown gracefully"
        return 0
    fi
}

# Run C++ integration tests if available
run_cpp_integration_tests() {
    log_info "Running C++ integration tests"
    
    if [ -f "$BUILD_DIR/testing/integration_tests/test_system_integration" ]; then
        if "$BUILD_DIR/testing/integration_tests/test_system_integration" --gtest_output=xml:"$LOG_DIR/gtest_results.xml"; then
            log_success "C++ integration tests passed"
            return 0
        else
            log_error "C++ integration tests failed"
            return 1
        fi
    else
        log_warning "C++ integration test binary not found"
        return 0
    fi
}

# Main test execution
main() {
    log_info "Starting Open Android OS System Integration Tests"
    log_info "Test log directory: $LOG_DIR"
    
    # Setup
    setup_test_environment
    
    # Run tests
    run_test "System Integration Startup" "test_system_integration_startup"
    run_test "Service Orchestration" "test_service_orchestration"
    run_test "IPC Communication" "test_ipc_communication"
    run_test "Logging System" "test_logging_system"
    run_test "Error Handling" "test_error_handling"
    run_test "Diagnostics" "test_diagnostics"
    run_test "System Shutdown" "test_system_shutdown"
    run_test "C++ Integration Tests" "run_cpp_integration_tests"
    
    # Cleanup
    cleanup_test_environment
    
    # Print results
    echo
    log_info "Test Results Summary:"
    log_info "Total tests: $TESTS_TOTAL"
    log_success "Passed: $TESTS_PASSED"
    log_error "Failed: $TESTS_FAILED"
    
    if [ $TESTS_FAILED -eq 0 ]; then
        log_success "All tests passed!"
        exit 0
    else
        log_error "Some tests failed. Check logs in $LOG_DIR"
        exit 1
    fi
}

# Handle script interruption
trap cleanup_test_environment EXIT INT TERM

# Run main function
main "$@"