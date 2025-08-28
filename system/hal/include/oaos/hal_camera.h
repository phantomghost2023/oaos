#pragma once

#include "oaos/hal.h"

#ifdef __cplusplus
extern "C" {
#endif

// Camera HAL interface

typedef enum {
    OAOS_CAMERA_FACING_BACK = 0,
    OAOS_CAMERA_FACING_FRONT = 1,
    OAOS_CAMERA_FACING_EXTERNAL = 2
} oaos_camera_facing_t;

typedef enum {
    OAOS_CAMERA_FORMAT_YUV420 = 0,
    OAOS_CAMERA_FORMAT_NV21 = 1,
    OAOS_CAMERA_FORMAT_JPEG = 2,
    OAOS_CAMERA_FORMAT_RAW = 3
} oaos_camera_format_t;

typedef struct {
    unsigned int width;
    unsigned int height;
    oaos_camera_format_t format;
    unsigned int fps;
} oaos_camera_config_t;

typedef struct {
    const char* camera_id;
    oaos_camera_facing_t facing;
    unsigned int max_width;
    unsigned int max_height;
    oaos_camera_format_t* supported_formats;
    size_t format_count;
    unsigned int* supported_fps;
    size_t fps_count;
} oaos_camera_info_t;

typedef struct {
    void* data;
    size_t size;
    oaos_camera_format_t format;
    unsigned int width;
    unsigned int height;
    uint64_t timestamp;
} oaos_camera_frame_t;

// Camera callback for frame delivery
typedef void (*oaos_camera_frame_callback_t)(const oaos_camera_frame_t* frame, void* user_data);

// Camera device operations
typedef struct {
    oaos_result_t (*get_info)(oaos_hal_device_handle_t device, oaos_camera_info_t* info);
    oaos_result_t (*configure)(oaos_hal_device_handle_t device, const oaos_camera_config_t* config);
    oaos_result_t (*start_preview)(oaos_hal_device_handle_t device, 
                                   oaos_camera_frame_callback_t callback, void* user_data);
    oaos_result_t (*stop_preview)(oaos_hal_device_handle_t device);
    oaos_result_t (*capture_frame)(oaos_hal_device_handle_t device, oaos_camera_frame_t* frame);
    oaos_result_t (*release_frame)(oaos_hal_device_handle_t device, oaos_camera_frame_t* frame);
} oaos_camera_device_ops_t;

// Camera HAL module registration
oaos_result_t oaos_hal_camera_register(void);

#ifdef __cplusplus
}
#endif