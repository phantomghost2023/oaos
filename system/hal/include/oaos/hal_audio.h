#pragma once

#include "oaos/hal.h"

#ifdef __cplusplus
extern "C" {
#endif

// Audio HAL interface

typedef enum {
    OAOS_AUDIO_DEVICE_SPEAKER = 0,
    OAOS_AUDIO_DEVICE_HEADPHONES = 1,
    OAOS_AUDIO_DEVICE_MICROPHONE = 2,
    OAOS_AUDIO_DEVICE_BLUETOOTH = 3,
    OAOS_AUDIO_DEVICE_USB = 4
} oaos_audio_device_type_t;

typedef enum {
    OAOS_AUDIO_FORMAT_PCM_16 = 0,
    OAOS_AUDIO_FORMAT_PCM_24 = 1,
    OAOS_AUDIO_FORMAT_PCM_32 = 2,
    OAOS_AUDIO_FORMAT_FLOAT = 3
} oaos_audio_format_t;

typedef struct {
    oaos_audio_format_t format;
    unsigned int sample_rate;    // Hz
    unsigned int channels;       // 1=mono, 2=stereo, etc.
    unsigned int buffer_size;    // frames
} oaos_audio_config_t;

typedef struct {
    const char* device_id;
    oaos_audio_device_type_t type;
    bool is_input;              // true for microphone, false for speaker
    bool is_available;
    oaos_audio_format_t* supported_formats;
    size_t format_count;
    unsigned int* supported_sample_rates;
    size_t sample_rate_count;
    unsigned int max_channels;
} oaos_audio_device_info_t;

typedef struct {
    void* data;
    size_t frames;
    oaos_audio_format_t format;
    unsigned int channels;
    uint64_t timestamp;
} oaos_audio_buffer_t;

// Audio callback for data delivery
typedef void (*oaos_audio_callback_t)(const oaos_audio_buffer_t* buffer, void* user_data);

// Audio device operations
typedef struct {
    oaos_result_t (*get_info)(oaos_hal_device_handle_t device, oaos_audio_device_info_t* info);
    oaos_result_t (*configure)(oaos_hal_device_handle_t device, const oaos_audio_config_t* config);
    oaos_result_t (*start_stream)(oaos_hal_device_handle_t device, 
                                  oaos_audio_callback_t callback, void* user_data);
    oaos_result_t (*stop_stream)(oaos_hal_device_handle_t device);
    oaos_result_t (*write_buffer)(oaos_hal_device_handle_t device, const oaos_audio_buffer_t* buffer);
    oaos_result_t (*read_buffer)(oaos_hal_device_handle_t device, oaos_audio_buffer_t* buffer);
    oaos_result_t (*set_volume)(oaos_hal_device_handle_t device, float volume); // 0.0 - 1.0
    oaos_result_t (*get_volume)(oaos_hal_device_handle_t device, float* volume);
} oaos_audio_device_ops_t;

// Audio HAL module registration
oaos_result_t oaos_hal_audio_register(void);

#ifdef __cplusplus
}
#endif