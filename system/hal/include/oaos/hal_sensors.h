#pragma once

#include "oaos/hal.h"

#ifdef __cplusplus
extern "C" {
#endif

// Sensors HAL interface

typedef enum {
    OAOS_SENSOR_ACCELEROMETER = 0,
    OAOS_SENSOR_GYROSCOPE = 1,
    OAOS_SENSOR_MAGNETOMETER = 2,
    OAOS_SENSOR_PROXIMITY = 3,
    OAOS_SENSOR_LIGHT = 4,
    OAOS_SENSOR_PRESSURE = 5,
    OAOS_SENSOR_TEMPERATURE = 6,
    OAOS_SENSOR_HUMIDITY = 7,
    OAOS_SENSOR_GPS = 8
} oaos_sensor_type_t;

typedef struct {
    float x, y, z;              // 3-axis sensors
    float accuracy;             // Accuracy estimate
    uint64_t timestamp;         // Nanoseconds since boot
} oaos_sensor_3axis_data_t;

typedef struct {
    float value;                // Single value sensors
    float accuracy;
    uint64_t timestamp;
} oaos_sensor_scalar_data_t;

typedef struct {
    double latitude;            // Degrees
    double longitude;           // Degrees
    double altitude;            // Meters above sea level
    float accuracy;             // Meters
    float speed;                // m/s
    float bearing;              // Degrees
    uint64_t timestamp;
} oaos_sensor_gps_data_t;

typedef union {
    oaos_sensor_3axis_data_t axis3;
    oaos_sensor_scalar_data_t scalar;
    oaos_sensor_gps_data_t gps;
} oaos_sensor_data_t;

typedef struct {
    const char* sensor_id;
    oaos_sensor_type_t type;
    const char* name;
    const char* vendor;
    float max_range;            // Maximum value
    float resolution;           // Smallest detectable change
    float power_consumption;    // mA
    unsigned int min_delay;     // Minimum sampling period (microseconds)
    unsigned int max_delay;     // Maximum sampling period (microseconds)
} oaos_sensor_info_t;

// Sensor callback for data delivery
typedef void (*oaos_sensor_callback_t)(oaos_sensor_type_t type, 
                                       const oaos_sensor_data_t* data, 
                                       void* user_data);

// Sensor device operations
typedef struct {
    oaos_result_t (*get_info)(oaos_hal_device_handle_t device, oaos_sensor_info_t* info);
    oaos_result_t (*enable)(oaos_hal_device_handle_t device, bool enable);
    oaos_result_t (*set_delay)(oaos_hal_device_handle_t device, unsigned int delay_us);
    oaos_result_t (*set_callback)(oaos_hal_device_handle_t device, 
                                  oaos_sensor_callback_t callback, void* user_data);
    oaos_result_t (*read_data)(oaos_hal_device_handle_t device, oaos_sensor_data_t* data);
    oaos_result_t (*calibrate)(oaos_hal_device_handle_t device);
} oaos_sensor_device_ops_t;

// Sensors HAL module registration
oaos_result_t oaos_hal_sensors_register(void);

#ifdef __cplusplus
}
#endif