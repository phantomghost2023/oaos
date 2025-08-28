#include "oaos/init.h"
#include "oaos/common.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

// Test service definition
static const oaos_service_definition_t test_service = {
    .name = "test_service",
    .description = "Test service for unit testing",
    .executable = "/bin/sleep",
    .arguments = (const char*[]){"sleep", "60", NULL},
    .environment = NULL,
    .dependencies = NULL,
    .critical = false,
    .oneshot = false,
    .restart_delay = 1,
    .max_restarts = 2
};

static const oaos_service_definition_t oneshot_service = {
    .name = "oneshot_test",
    .description = "One-shot test service",
    .executable = "/bin/true",
    .arguments = NULL,
    .environment = NULL,
    .dependencies = NULL,
    .critical = false,
    .oneshot = true,
    .restart_delay = 0,
    .max_restarts = 0
};

void test_init_system_lifecycle(void)
{
    printf("Testing init system lifecycle...\n");
    
    // Test initialization
    oaos_result_t result = oaos_init_system();
    assert(result == OAOS_SUCCESS);
    
    // Test double initialization
    result = oaos_init_system();
    assert(result == OAOS_SUCCESS);
    
    // Test cleanup
    result = oaos_init_cleanup();
    assert(result == OAOS_SUCCESS);
    
    // Test double cleanup
    result = oaos_init_cleanup();
    assert(result == OAOS_SUCCESS);
    
    printf("Init system lifecycle test passed\n");
}

void test_service_registration(void)
{
    printf("Testing service registration...\n");
    
    // Initialize system
    oaos_result_t result = oaos_init_system();
    assert(result == OAOS_SUCCESS);
    
    // Register service
    result = oaos_init_register_service(&test_service);
    assert(result == OAOS_SUCCESS);
    
    // Test duplicate registration
    result = oaos_init_register_service(&test_service);
    assert(result == OAOS_ERROR_INVALID_PARAM);
    
    // Check service state
    oaos_service_state_t state = oaos_init_get_service_state("test_service");
    assert(state == OAOS_SERVICE_STATE_STOPPED);
    
    // Check non-existent service
    state = oaos_init_get_service_state("nonexistent");
    assert(state == OAOS_SERVICE_STATE_FAILED);
    
    oaos_init_cleanup();
    printf("Service registration test passed\n");
}

void test_service_lifecycle(void)
{
    printf("Testing service lifecycle...\n");
    
    // Skip this test if not running as root (can't start services)
    if (getuid() != 0) {
        printf("Skipping service lifecycle test (not root)\n");
        return;
    }
    
    // Initialize system
    oaos_result_t result = oaos_init_system();
    assert(result == OAOS_SUCCESS);
    
    // Register service
    result = oaos_init_register_service(&test_service);
    assert(result == OAOS_SUCCESS);
    
    // Start service
    result = oaos_init_start_service("test_service");
    assert(result == OAOS_SUCCESS);
    
    // Check service is running
    sleep(1); // Give service time to start
    oaos_service_state_t state = oaos_init_get_service_state("test_service");
    assert(state == OAOS_SERVICE_STATE_RUNNING);
    
    // Stop service
    result = oaos_init_stop_service("test_service");
    assert(result == OAOS_SUCCESS);
    
    // Wait for service to stop
    sleep(2);
    state = oaos_init_get_service_state("test_service");
    assert(state == OAOS_SERVICE_STATE_STOPPED);
    
    oaos_init_cleanup();
    printf("Service lifecycle test passed\n");
}

void test_oneshot_service(void)
{
    printf("Testing one-shot service...\n");
    
    // Skip this test if not running as root
    if (getuid() != 0) {
        printf("Skipping one-shot service test (not root)\n");
        return;
    }
    
    // Initialize system
    oaos_result_t result = oaos_init_system();
    assert(result == OAOS_SUCCESS);
    
    // Register one-shot service
    result = oaos_init_register_service(&oneshot_service);
    assert(result == OAOS_SUCCESS);
    
    // Start service
    result = oaos_init_start_service("oneshot_test");
    assert(result == OAOS_SUCCESS);
    
    // Wait for service to complete
    sleep(2);
    oaos_service_state_t state = oaos_init_get_service_state("oneshot_test");
    assert(state == OAOS_SERVICE_STATE_STOPPED);
    
    oaos_init_cleanup();
    printf("One-shot service test passed\n");
}

void test_boot_stages(void)
{
    printf("Testing boot stages...\n");
    
    // Initialize system
    oaos_result_t result = oaos_init_system();
    assert(result == OAOS_SUCCESS);
    
    // Check initial stage
    oaos_boot_stage_t stage = oaos_init_get_boot_stage();
    assert(stage == OAOS_BOOT_STAGE_EARLY);
    
    // Advance stages
    result = oaos_init_advance_boot_stage(OAOS_BOOT_STAGE_MOUNT);
    assert(result == OAOS_SUCCESS);
    stage = oaos_init_get_boot_stage();
    assert(stage == OAOS_BOOT_STAGE_MOUNT);
    
    result = oaos_init_advance_boot_stage(OAOS_BOOT_STAGE_SERVICES);
    assert(result == OAOS_SUCCESS);
    stage = oaos_init_get_boot_stage();
    assert(stage == OAOS_BOOT_STAGE_SERVICES);
    
    // Test invalid stage advancement (backwards)
    result = oaos_init_advance_boot_stage(OAOS_BOOT_STAGE_MOUNT);
    assert(result == OAOS_ERROR_INVALID_PARAM);
    
    // Advance to ready
    result = oaos_init_advance_boot_stage(OAOS_BOOT_STAGE_FRAMEWORK);
    assert(result == OAOS_SUCCESS);
    result = oaos_init_advance_boot_stage(OAOS_BOOT_STAGE_APPS);
    assert(result == OAOS_SUCCESS);
    result = oaos_init_advance_boot_stage(OAOS_BOOT_STAGE_READY);
    assert(result == OAOS_SUCCESS);
    
    // Check boot complete
    assert(oaos_init_is_boot_complete() == true);
    
    oaos_init_cleanup();
    printf("Boot stages test passed\n");
}

void test_recovery_modes(void)
{
    printf("Testing recovery modes...\n");
    
    // Test safe mode
    assert(oaos_init_is_safe_mode() == false);
    oaos_result_t result = oaos_init_enter_safe_mode();
    assert(result == OAOS_SUCCESS);
    assert(oaos_init_is_safe_mode() == true);
    
    // Test recovery mode
    assert(oaos_init_is_recovery_mode() == false);
    result = oaos_init_enter_recovery_mode();
    assert(result == OAOS_SUCCESS);
    assert(oaos_init_is_recovery_mode() == true);
    
    printf("Recovery modes test passed\n");
}

int main(void)
{
    printf("Running init system tests...\n\n");
    
    test_init_system_lifecycle();
    test_service_registration();
    test_service_lifecycle();
    test_oneshot_service();
    test_boot_stages();
    test_recovery_modes();
    
    printf("\nAll init system tests passed!\n");
    return 0;
}