#include "oaos/hal.h"
#include "oaos/common.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Test HAL module implementation
static oaos_result_t test_module_init(void)
{
    printf("Test module initialized\n");
    return OAOS_SUCCESS;
}

static oaos_result_t test_module_cleanup(void)
{
    printf("Test module cleaned up\n");
    return OAOS_SUCCESS;
}

static oaos_result_t test_enumerate_devices(oaos_hal_device_handle_t** devices, size_t* count)
{
    *devices = NULL;
    *count = 0;
    return OAOS_SUCCESS;
}

static oaos_result_t test_open_device(const char* device_id, oaos_hal_device_handle_t* device)
{
    *device = NULL;
    return OAOS_SUCCESS;
}

static oaos_result_t test_close_device(oaos_hal_device_handle_t device)
{
    return OAOS_SUCCESS;
}

static const oaos_hal_module_interface_t test_module = {
    .type = OAOS_HAL_SENSORS,
    .name = "test_sensors",
    .version = "1.0.0",
    .init = test_module_init,
    .cleanup = test_module_cleanup,
    .enumerate_devices = test_enumerate_devices,
    .open_device = test_open_device,
    .close_device = test_close_device
};

void test_hal_initialization(void)
{
    printf("Testing HAL initialization...\n");
    
    // Test initialization
    oaos_result_t result = oaos_hal_init();
    assert(result == OAOS_SUCCESS);
    
    // Test double initialization
    result = oaos_hal_init();
    assert(result == OAOS_SUCCESS);
    
    printf("HAL initialization test passed\n");
}

void test_hal_module_registration(void)
{
    printf("Testing HAL module registration...\n");
    
    // Register test module
    oaos_result_t result = oaos_hal_register_module(&test_module);
    assert(result == OAOS_SUCCESS);
    
    // Test duplicate registration
    result = oaos_hal_register_module(&test_module);
    assert(result == OAOS_ERROR_INVALID_PARAM);
    
    // Get registered module
    oaos_hal_module_handle_t module = oaos_hal_get_module(OAOS_HAL_SENSORS);
    assert(module != NULL);
    
    // Test getting non-existent module
    module = oaos_hal_get_module(OAOS_HAL_CAMERA);
    assert(module == NULL);
    
    printf("HAL module registration test passed\n");
}

void test_hal_module_unregistration(void)
{
    printf("Testing HAL module unregistration...\n");
    
    // Unregister module
    oaos_result_t result = oaos_hal_unregister_module(OAOS_HAL_SENSORS);
    assert(result == OAOS_SUCCESS);
    
    // Test unregistering non-existent module
    result = oaos_hal_unregister_module(OAOS_HAL_CAMERA);
    assert(result == OAOS_ERROR_NOT_FOUND);
    
    // Verify module is gone
    oaos_hal_module_handle_t module = oaos_hal_get_module(OAOS_HAL_SENSORS);
    assert(module == NULL);
    
    printf("HAL module unregistration test passed\n");
}

void test_hal_power_management(void)
{
    printf("Testing HAL power management...\n");
    
    oaos_hal_power_status_t status;
    
    // Get power status
    oaos_result_t result = oaos_hal_get_power_status(&status);
    assert(result == OAOS_SUCCESS);
    assert(status.battery_level <= 100);
    
    // Set power mode
    result = oaos_hal_set_power_mode(true);
    assert(result == OAOS_SUCCESS);
    
    // Verify power mode change
    result = oaos_hal_get_power_status(&status);
    assert(result == OAOS_SUCCESS);
    assert(status.low_power_mode == true);
    
    // Reset power mode
    result = oaos_hal_set_power_mode(false);
    assert(result == OAOS_SUCCESS);
    
    printf("HAL power management test passed\n");
}

void test_hal_cleanup(void)
{
    printf("Testing HAL cleanup...\n");
    
    // Test cleanup
    oaos_result_t result = oaos_hal_cleanup();
    assert(result == OAOS_SUCCESS);
    
    // Test double cleanup
    result = oaos_hal_cleanup();
    assert(result == OAOS_SUCCESS);
    
    printf("HAL cleanup test passed\n");
}

int main(void)
{
    printf("Running HAL core tests...\n\n");
    
    test_hal_initialization();
    test_hal_module_registration();
    test_hal_module_unregistration();
    test_hal_power_management();
    test_hal_cleanup();
    
    printf("\nAll HAL core tests passed!\n");
    return 0;
}