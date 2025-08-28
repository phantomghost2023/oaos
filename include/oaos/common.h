#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Common types and definitions for Open Android OS

// Result codes
typedef enum {
    OAOS_SUCCESS = 0,
    OAOS_ERROR_INVALID_PARAM = -1,
    OAOS_ERROR_NO_MEMORY = -2,
    OAOS_ERROR_NOT_FOUND = -3,
    OAOS_ERROR_PERMISSION_DENIED = -4,
    OAOS_ERROR_IO = -5,
    OAOS_ERROR_TIMEOUT = -6,
    OAOS_ERROR_NOT_IMPLEMENTED = -7
} oaos_result_t;

// UUID type
typedef struct {
    uint8_t bytes[16];
} oaos_uuid_t;

// String utilities
#define OAOS_MAX_PATH_LEN 4096
#define OAOS_MAX_NAME_LEN 256

// Logging levels
typedef enum {
    OAOS_LOG_ERROR = 0,
    OAOS_LOG_WARN = 1,
    OAOS_LOG_INFO = 2,
    OAOS_LOG_DEBUG = 3,
    OAOS_LOG_VERBOSE = 4
} oaos_log_level_t;

// Logging function
void oaos_log(oaos_log_level_t level, const char* tag, const char* format, ...);

// Memory utilities
void* oaos_malloc(size_t size);
void* oaos_calloc(size_t count, size_t size);
void* oaos_realloc(void* ptr, size_t size);
void oaos_free(void* ptr);

// String utilities
char* oaos_strdup(const char* str);
int oaos_strcmp(const char* s1, const char* s2);
size_t oaos_strlen(const char* str);

#ifdef __cplusplus
}
#endif