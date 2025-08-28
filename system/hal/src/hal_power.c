#include "oaos/hal.h"
#include "oaos/common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Power management HAL implementation

static struct {
    bool initialized;
    oaos_hal_power_status_t current_status;
    bool low_power_mode;
} g_power_state = { .initialized = false };

// Read battery information from sysfs
static oaos_result_t read_battery_info(oaos_hal_power_status_t* status)
{
    FILE* fp;
    char buffer[256];
    
    // Read battery capacity
    fp = fopen("/sys/class/power_supply/battery/capacity", "r");
    if (fp) {
        if (fgets(buffer, sizeof(buffer), fp)) {
            status->battery_level = (unsigned int)atoi(buffer);
            if (status->battery_level > 100) {
                status->battery_level = 100;
            }
        }
        fclose(fp);
    } else {
        // Fallback: assume 50% if can't read
        status->battery_level = 50;
    }
    
    // Read charging status
    fp = fopen("/sys/class/power_supply/battery/status", "r");
    if (fp) {
        if (fgets(buffer, sizeof(buffer), fp)) {
            status->is_charging = (strstr(buffer, "Charging") != NULL);
        }
        fclose(fp);
    } else {
        status->is_charging = false;
    }
    
    // Calculate estimated runtime (simplified)
    if (status->is_charging) {
        status->estimated_runtime = 0; // Charging
    } else {
        // Rough estimate: 10 hours at 100%, scaled linearly
        status->estimated_runtime = (status->battery_level * 600) / 100; // minutes
        if (g_power_state.low_power_mode) {
            status->estimated_runtime *= 2; // Double in power save mode
        }
    }
    
    status->low_power_mode = g_power_state.low_power_mode;
    
    return OAOS_SUCCESS;
}

// Write power management settings
static oaos_result_t write_power_settings(bool low_power_mode)
{
    FILE* fp;
    
    // Set CPU governor
    fp = fopen("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", "w");
    if (fp) {
        if (low_power_mode) {
            fprintf(fp, "powersave");
        } else {
            fprintf(fp, "schedutil");
        }
        fclose(fp);
    }
    
    // Set display brightness (if available)
    fp = fopen("/sys/class/backlight/backlight/brightness", "w");
    if (fp) {
        if (low_power_mode) {
            fprintf(fp, "50"); // Reduce brightness
        } else {
            fprintf(fp, "200"); // Normal brightness
        }
        fclose(fp);
    }
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_hal_get_power_status(oaos_hal_power_status_t* status)
{
    if (!status) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    if (!g_power_state.initialized) {
        // Initialize with default values
        memset(&g_power_state.current_status, 0, sizeof(g_power_state.current_status));
        g_power_state.current_status.battery_level = 50;
        g_power_state.current_status.is_charging = false;
        g_power_state.current_status.low_power_mode = false;
        g_power_state.current_status.estimated_runtime = 300; // 5 hours
        g_power_state.low_power_mode = false;
        g_power_state.initialized = true;
    }
    
    // Update current status
    oaos_result_t result = read_battery_info(&g_power_state.current_status);
    if (result != OAOS_SUCCESS) {
        return result;
    }
    
    // Copy to output
    memcpy(status, &g_power_state.current_status, sizeof(oaos_hal_power_status_t));
    
    return OAOS_SUCCESS;
}

oaos_result_t oaos_hal_set_power_mode(bool low_power_mode)
{
    if (!g_power_state.initialized) {
        oaos_hal_power_status_t dummy;
        oaos_hal_get_power_status(&dummy); // Initialize
    }
    
    if (g_power_state.low_power_mode == low_power_mode) {
        return OAOS_SUCCESS; // No change needed
    }
    
    g_power_state.low_power_mode = low_power_mode;
    
    // Apply power settings
    oaos_result_t result = write_power_settings(low_power_mode);
    if (result != OAOS_SUCCESS) {
        oaos_log(OAOS_LOG_WARN, "HAL_POWER", "Failed to apply power settings");
    }
    
    oaos_log(OAOS_LOG_INFO, "HAL_POWER", "Power mode changed to %s", 
             low_power_mode ? "low power" : "normal");
    
    return OAOS_SUCCESS;
}