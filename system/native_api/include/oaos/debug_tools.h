#ifndef OAOS_DEBUG_TOOLS_H
#define OAOS_DEBUG_TOOLS_H

#include "native_api.h"

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct debug_session debug_session_t;
typedef struct profiler_session profiler_session_t;

// Debug event types
typedef enum {
    DEBUG_EVENT_BREAKPOINT_HIT,
    DEBUG_EVENT_EXCEPTION,
    DEBUG_EVENT_THREAD_CREATED,
    DEBUG_EVENT_THREAD_EXITED,
    DEBUG_EVENT_MODULE_LOADED,
    DEBUG_EVENT_MODULE_UNLOADED,
    DEBUG_EVENT_OUTPUT_STRING
} debug_event_type_t;

// Debug event structure
typedef struct {
    debug_event_type_t type;
    uint32_t thread_id;
    uint64_t address;
    char message[512];
    void* extra_data;
} debug_event_t;

// Profiler types
typedef enum {
    PROFILER_TYPE_CPU,
    PROFILER_TYPE_MEMORY,
    PROFILER_TYPE_GPU,
    PROFILER_TYPE_NETWORK,
    PROFILER_TYPE_BATTERY,
    PROFILER_TYPE_CUSTOM
} profiler_type_t;

// Performance metrics
typedef struct {
    double cpu_usage_percent;
    uint64_t memory_used_bytes;
    uint64_t memory_peak_bytes;
    uint32_t gpu_usage_percent;
    uint64_t network_bytes_sent;
    uint64_t network_bytes_received;
    double battery_drain_rate;
    uint32_t frame_rate;
    double frame_time_ms;
} performance_metrics_t;

// Debug callback types
typedef void (*debug_event_callback_t)(const debug_event_t* event, void* user_data);
typedef void (*profiler_sample_callback_t)(const performance_metrics_t* metrics, void* user_data);

// Debug session management
native_api_result_t debug_create_session(const char* target_process,
                                         debug_event_callback_t callback,
                                         void* user_data,
                                         debug_session_t** session);
void debug_destroy_session(debug_session_t* session);
native_api_result_t debug_attach_to_process(debug_session_t* session, uint32_t process_id);
native_api_result_t debug_detach_from_process(debug_session_t* session);

// Breakpoint management
native_api_result_t debug_set_breakpoint(debug_session_t* session,
                                         const char* file_path,
                                         uint32_t line_number);
native_api_result_t debug_set_address_breakpoint(debug_session_t* session,
                                                 uint64_t address);
native_api_result_t debug_remove_breakpoint(debug_session_t* session,
                                            const char* file_path,
                                            uint32_t line_number);
native_api_result_t debug_remove_address_breakpoint(debug_session_t* session,
                                                    uint64_t address);
native_api_result_t debug_list_breakpoints(debug_session_t* session,
                                           char* breakpoints_buffer,
                                           size_t buffer_size);

// Execution control
native_api_result_t debug_continue_execution(debug_session_t* session);
native_api_result_t debug_step_over(debug_session_t* session);
native_api_result_t debug_step_into(debug_session_t* session);
native_api_result_t debug_step_out(debug_session_t* session);
native_api_result_t debug_pause_execution(debug_session_t* session);

// Variable inspection
native_api_result_t debug_get_local_variables(debug_session_t* session,
                                              uint32_t thread_id,
                                              char* variables_buffer,
                                              size_t buffer_size);
native_api_result_t debug_get_global_variables(debug_session_t* session,
                                               char* variables_buffer,
                                               size_t buffer_size);
native_api_result_t debug_evaluate_expression(debug_session_t* session,
                                              uint32_t thread_id,
                                              const char* expression,
                                              char* result_buffer,
                                              size_t buffer_size);

// Stack trace
native_api_result_t debug_get_stack_trace(debug_session_t* session,
                                          uint32_t thread_id,
                                          char* stack_trace_buffer,
                                          size_t buffer_size);
native_api_result_t debug_get_thread_list(debug_session_t* session,
                                          uint32_t* thread_ids,
                                          size_t* thread_count);

// Memory inspection
native_api_result_t debug_read_memory(debug_session_t* session,
                                      uint64_t address,
                                      void* buffer,
                                      size_t size);
native_api_result_t debug_write_memory(debug_session_t* session,
                                       uint64_t address,
                                       const void* buffer,
                                       size_t size);

// Profiler session management
native_api_result_t profiler_create_session(profiler_type_t type,
                                            uint32_t sample_interval_ms,
                                            profiler_sample_callback_t callback,
                                            void* user_data,
                                            profiler_session_t** session);
void profiler_destroy_session(profiler_session_t* session);
native_api_result_t profiler_start(profiler_session_t* session);
native_api_result_t profiler_stop(profiler_session_t* session);
native_api_result_t profiler_pause(profiler_session_t* session);
native_api_result_t profiler_resume(profiler_session_t* session);

// Profiler data collection
native_api_result_t profiler_get_current_metrics(profiler_session_t* session,
                                                 performance_metrics_t* metrics);
native_api_result_t profiler_save_report(profiler_session_t* session,
                                         const char* output_file,
                                         const char* format);
native_api_result_t profiler_analyze_report(const char* report_file,
                                            char* analysis_buffer,
                                            size_t buffer_size);

// CPU profiling
native_api_result_t profiler_get_cpu_usage(profiler_session_t* session,
                                           uint32_t* process_cpu_percent,
                                           uint32_t* system_cpu_percent);
native_api_result_t profiler_get_cpu_hotspots(profiler_session_t* session,
                                              char* hotspots_buffer,
                                              size_t buffer_size);

// Memory profiling
native_api_result_t profiler_get_memory_usage(profiler_session_t* session,
                                              uint64_t* heap_used,
                                              uint64_t* heap_total,
                                              uint64_t* stack_used);
native_api_result_t profiler_detect_memory_leaks(profiler_session_t* session,
                                                 char* leaks_buffer,
                                                 size_t buffer_size);
native_api_result_t profiler_get_allocation_stats(profiler_session_t* session,
                                                  char* stats_buffer,
                                                  size_t buffer_size);

// GPU profiling
native_api_result_t profiler_get_gpu_usage(profiler_session_t* session,
                                           uint32_t* gpu_percent,
                                           uint32_t* vram_used_mb);
native_api_result_t profiler_get_render_stats(profiler_session_t* session,
                                              uint32_t* fps,
                                              double* frame_time_ms,
                                              uint32_t* draw_calls);

// Network profiling
native_api_result_t profiler_get_network_stats(profiler_session_t* session,
                                               uint64_t* bytes_sent,
                                               uint64_t* bytes_received,
                                               uint32_t* active_connections);

// Battery profiling
native_api_result_t profiler_get_battery_stats(profiler_session_t* session,
                                               double* drain_rate_mah,
                                               uint32_t* battery_percent,
                                               double* temperature_celsius);

// Custom profiling
native_api_result_t profiler_add_custom_counter(profiler_session_t* session,
                                                const char* counter_name,
                                                const char* counter_unit);
native_api_result_t profiler_update_custom_counter(profiler_session_t* session,
                                                   const char* counter_name,
                                                   double value);
native_api_result_t profiler_add_custom_event(profiler_session_t* session,
                                              const char* event_name,
                                              const char* event_data);

// Log analysis
native_api_result_t debug_capture_logs(debug_session_t* session,
                                       const char* log_level,
                                       const char* output_file);
native_api_result_t debug_analyze_logs(const char* log_file,
                                       const char* pattern,
                                       char* analysis_buffer,
                                       size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif // OAOS_DEBUG_TOOLS_H