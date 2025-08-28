#ifndef OAOS_DEVELOPER_SDK_H
#define OAOS_DEVELOPER_SDK_H

#include "native_api.h"

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct sdk_context sdk_context_t;
typedef struct sdk_project sdk_project_t;

// SDK configuration
typedef struct {
    char sdk_path[256];
    char tools_path[256];
    char templates_path[256];
    char documentation_path[256];
    bool enable_hot_reload;
    bool enable_debugging;
    uint16_t debug_port;
} sdk_config_t;

// Project types
typedef enum {
    SDK_PROJECT_NATIVE_CPP,
    SDK_PROJECT_NATIVE_RUST,
    SDK_PROJECT_FLUTTER,
    SDK_PROJECT_REACT_NATIVE,
    SDK_PROJECT_WEBVIEW,
    SDK_PROJECT_HYBRID
} sdk_project_type_t;

// Build configuration
typedef struct {
    bool debug_build;
    bool optimize;
    bool strip_symbols;
    char target_arch[32];
    char output_directory[256];
    char* additional_flags;
} sdk_build_config_t;

// Project template
typedef struct {
    char name[128];
    char description[512];
    sdk_project_type_t type;
    char template_path[256];
    char* required_dependencies;
} sdk_project_template_t;

// SDK initialization
native_api_result_t sdk_init(const sdk_config_t* config, sdk_context_t** context);
void sdk_cleanup(sdk_context_t* context);

// Project management
native_api_result_t sdk_create_project(sdk_context_t* context,
                                       const char* project_name,
                                       const char* project_path,
                                       sdk_project_type_t type,
                                       const char* template_name,
                                       sdk_project_t** project);
native_api_result_t sdk_open_project(sdk_context_t* context,
                                     const char* project_path,
                                     sdk_project_t** project);
void sdk_close_project(sdk_project_t* project);

// Project templates
native_api_result_t sdk_get_available_templates(sdk_context_t* context,
                                                sdk_project_template_t* templates,
                                                size_t* template_count);
native_api_result_t sdk_install_template(sdk_context_t* context,
                                         const char* template_url,
                                         const char* template_name);

// Build system
native_api_result_t sdk_build_project(sdk_project_t* project,
                                      const sdk_build_config_t* config);
native_api_result_t sdk_clean_project(sdk_project_t* project);
native_api_result_t sdk_install_project(sdk_project_t* project,
                                        const char* target_device);

// Dependency management
native_api_result_t sdk_add_dependency(sdk_project_t* project,
                                       const char* dependency_name,
                                       const char* version);
native_api_result_t sdk_remove_dependency(sdk_project_t* project,
                                          const char* dependency_name);
native_api_result_t sdk_update_dependencies(sdk_project_t* project);

// Code generation
native_api_result_t sdk_generate_bindings(sdk_project_t* project,
                                          const char* interface_file,
                                          const char* target_language);
native_api_result_t sdk_generate_boilerplate(sdk_project_t* project,
                                             const char* component_type,
                                             const char* component_name);

// Documentation
native_api_result_t sdk_generate_documentation(sdk_project_t* project,
                                               const char* output_format);
native_api_result_t sdk_get_api_documentation(sdk_context_t* context,
                                              const char* api_name,
                                              char* documentation_buffer,
                                              size_t buffer_size);

// Testing support
native_api_result_t sdk_run_tests(sdk_project_t* project,
                                  const char* test_suite);
native_api_result_t sdk_generate_test_template(sdk_project_t* project,
                                               const char* test_name,
                                               const char* test_type);

// Debugging support
native_api_result_t sdk_start_debug_session(sdk_project_t* project,
                                            const char* target_device,
                                            void** debug_session);
native_api_result_t sdk_stop_debug_session(void* debug_session);
native_api_result_t sdk_set_breakpoint(void* debug_session,
                                       const char* file_path,
                                       uint32_t line_number);
native_api_result_t sdk_remove_breakpoint(void* debug_session,
                                          const char* file_path,
                                          uint32_t line_number);

// Performance profiling
native_api_result_t sdk_start_profiling(sdk_project_t* project,
                                        const char* profile_type,
                                        void** profiler_session);
native_api_result_t sdk_stop_profiling(void* profiler_session,
                                       const char* output_file);
native_api_result_t sdk_analyze_performance(const char* profile_file,
                                            char* analysis_buffer,
                                            size_t buffer_size);

// Device management
native_api_result_t sdk_list_connected_devices(sdk_context_t* context,
                                               char* device_list_buffer,
                                               size_t buffer_size);
native_api_result_t sdk_install_on_device(sdk_project_t* project,
                                          const char* device_id,
                                          const char* package_path);
native_api_result_t sdk_launch_on_device(sdk_project_t* project,
                                         const char* device_id);

// Asset management
native_api_result_t sdk_add_asset(sdk_project_t* project,
                                  const char* asset_path,
                                  const char* asset_type);
native_api_result_t sdk_optimize_assets(sdk_project_t* project);
native_api_result_t sdk_generate_asset_catalog(sdk_project_t* project);

// Localization support
native_api_result_t sdk_extract_strings(sdk_project_t* project,
                                        const char* output_file);
native_api_result_t sdk_add_localization(sdk_project_t* project,
                                         const char* language_code,
                                         const char* strings_file);

// Plugin development
native_api_result_t sdk_create_plugin_template(sdk_context_t* context,
                                               const char* plugin_name,
                                               const char* plugin_path,
                                               sdk_project_type_t target_type);
native_api_result_t sdk_package_plugin(sdk_project_t* plugin_project,
                                       const char* output_path);

// Integration helpers
native_api_result_t sdk_setup_oaos_integration(sdk_project_t* project);
native_api_result_t sdk_add_system_service_binding(sdk_project_t* project,
                                                   const char* service_name);
native_api_result_t sdk_generate_ui_framework_bindings(sdk_project_t* project,
                                                       const char* target_language);

#ifdef __cplusplus
}
#endif

#endif // OAOS_DEVELOPER_SDK_H