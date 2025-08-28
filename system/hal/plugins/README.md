# HAL Plugins

This directory contains device-specific HAL plugin implementations.

## Plugin Architecture

HAL plugins are dynamically loadable modules that implement device-specific functionality for:

- Camera devices
- Audio devices  
- Sensors
- Display controllers
- Input devices
- Connectivity modules

## Creating a Plugin

1. Implement the appropriate HAL interface (e.g., `oaos_hal_camera.h`)
2. Create a shared library with the plugin implementation
3. Register the plugin module using `oaos_hal_register_module()`
4. Install the plugin to `/system/lib/hal/` directory

## Example Plugin Structure

```c
#include "oaos/hal_camera.h"

static oaos_result_t my_camera_init(void) {
    // Initialize camera hardware
    return OAOS_SUCCESS;
}

static const oaos_hal_module_interface_t my_camera_module = {
    .type = OAOS_HAL_CAMERA,
    .name = "my_camera_v1",
    .version = "1.0.0",
    .init = my_camera_init,
    // ... other callbacks
};

// Plugin entry point
oaos_result_t oaos_hal_plugin_init(void) {
    return oaos_hal_register_module(&my_camera_module);
}
```

## Device-Specific Plugins

- `qualcomm/`: Qualcomm Snapdragon SoC plugins
- `mediatek/`: MediaTek SoC plugins  
- `samsung/`: Samsung Exynos SoC plugins
- `generic/`: Generic/reference implementations