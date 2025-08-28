#include "oaos/hal.h"
#include "oaos/common.h"
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

// HAL core implementation

#define MAX_HAL_MODULES 16

struct oaos_hal_module {
    oaos_hal_module_interface_t interface;
    bool initialized;
    void* private_data;
};

struct oaos_hal_device {
    oaos_hal_device_interface_t interface;
    oaos_hal_module_handle_t module;
    bool active;
    void* private_data;
};

// Global HAL state
static struct {
    bool initialized;
    pthread_mutex_t mutex;
    struct oaos_hal_module modules[MAX_HAL_MODULES];
    size_t module_count;
} g_hal_state = { .initialized = false };

oaos_result_t oaos_hal_init(void)
{
    if (g_hal_state.initialized) {
        return OAOS_SUCCESS;
    }
    
    // Initialize mutex
    if (pthread_mutex_init(&g_hal_state.mutex, NULL) != 0) {
        oaos_log(OAOS_LOG_ERROR, "HAL", "Failed to initialize mutex");
        return OAOS_ERROR_NO_MEMORY;
    }
    
    // Clear module array
    memset(g_hal_state.modules, 0, sizeof(g_hal_state.modules));
    g_hal_state.module_count = 0;
    
    g_hal_state.initialized = true;
    
    oaos_log(OAOS_LOG_INFO, "HAL", "Hardware Abstraction Layer initialized");
    return OAOS_SUCCESS;
}

oaos_result_t oaos_hal_cleanup(void)
{
    if (!g_hal_state.initialized) {
        return OAOS_SUCCESS;
    }
    
    pthread_mutex_lock(&g_hal_state.mutex);
    
    // Cleanup all registered modules
    for (size_t i = 0; i < g_hal_state.module_count; i++) {
        struct oaos_hal_module* module = &g_hal_state.modules[i];
        if (module->initialized && module->interface.cleanup) {
            module->interface.cleanup();
        }
    }
    
    g_hal_state.module_count = 0;
    g_hal_state.initialized = false;
    
    pthread_mutex_unlock(&g_hal_state.mutex);
    pthread_mutex_destroy(&g_hal_state.mutex);
    
    oaos_log(OAOS_LOG_INFO, "HAL", "Hardware Abstraction Layer cleaned up");
    return OAOS_SUCCESS;
}

oaos_result_t oaos_hal_register_module(const oaos_hal_module_interface_t* module)
{
    if (!g_hal_state.initialized) {
        return OAOS_ERROR_NOT_FOUND;
    }
    
    if (!module || !module->name) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_hal_state.mutex);
    
    // Check if module already registered
    for (size_t i = 0; i < g_hal_state.module_count; i++) {
        if (g_hal_state.modules[i].interface.type == module->type) {
            pthread_mutex_unlock(&g_hal_state.mutex);
            oaos_log(OAOS_LOG_WARN, "HAL", "Module type %d already registered", module->type);
            return OAOS_ERROR_INVALID_PARAM;
        }
    }
    
    // Check capacity
    if (g_hal_state.module_count >= MAX_HAL_MODULES) {
        pthread_mutex_unlock(&g_hal_state.mutex);
        oaos_log(OAOS_LOG_ERROR, "HAL", "Maximum number of modules reached");
        return OAOS_ERROR_NO_MEMORY;
    }
    
    // Register module
    struct oaos_hal_module* hal_module = &g_hal_state.modules[g_hal_state.module_count];
    memcpy(&hal_module->interface, module, sizeof(oaos_hal_module_interface_t));
    hal_module->initialized = false;
    hal_module->private_data = NULL;
    
    // Initialize module
    if (module->init) {
        oaos_result_t result = module->init();
        if (result != OAOS_SUCCESS) {
            pthread_mutex_unlock(&g_hal_state.mutex);
            oaos_log(OAOS_LOG_ERROR, "HAL", "Failed to initialize module %s", module->name);
            return result;
        }
    }
    
    hal_module->initialized = true;
    g_hal_state.module_count++;
    
    pthread_mutex_unlock(&g_hal_state.mutex);
    
    oaos_log(OAOS_LOG_INFO, "HAL", "Registered module: %s (type %d)", module->name, module->type);
    return OAOS_SUCCESS;
}

oaos_result_t oaos_hal_unregister_module(oaos_hal_module_type_t type)
{
    if (!g_hal_state.initialized) {
        return OAOS_ERROR_NOT_FOUND;
    }
    
    pthread_mutex_lock(&g_hal_state.mutex);
    
    // Find and remove module
    for (size_t i = 0; i < g_hal_state.module_count; i++) {
        struct oaos_hal_module* module = &g_hal_state.modules[i];
        if (module->interface.type == type) {
            // Cleanup module
            if (module->initialized && module->interface.cleanup) {
                module->interface.cleanup();
            }
            
            // Shift remaining modules
            memmove(&g_hal_state.modules[i], &g_hal_state.modules[i + 1],
                    (g_hal_state.module_count - i - 1) * sizeof(struct oaos_hal_module));
            g_hal_state.module_count--;
            
            pthread_mutex_unlock(&g_hal_state.mutex);
            oaos_log(OAOS_LOG_INFO, "HAL", "Unregistered module type %d", type);
            return OAOS_SUCCESS;
        }
    }
    
    pthread_mutex_unlock(&g_hal_state.mutex);
    return OAOS_ERROR_NOT_FOUND;
}

oaos_hal_module_handle_t oaos_hal_get_module(oaos_hal_module_type_t type)
{
    if (!g_hal_state.initialized) {
        return NULL;
    }
    
    pthread_mutex_lock(&g_hal_state.mutex);
    
    for (size_t i = 0; i < g_hal_state.module_count; i++) {
        struct oaos_hal_module* module = &g_hal_state.modules[i];
        if (module->interface.type == type && module->initialized) {
            pthread_mutex_unlock(&g_hal_state.mutex);
            return module;
        }
    }
    
    pthread_mutex_unlock(&g_hal_state.mutex);
    return NULL;
}