# Open Android OS System Services CMakeLists.txt

cmake_minimum_required(VERSION 3.16)

# System Integration Manager
add_executable(system_integration_manager
    system_integration_manager.c
    ipc_framework.c
    event_system.c
    error_recovery.c
    diagnostics.c
)

target_include_directories(system_integration_manager PRIVATE
    ${CMAKE_SOURCE_DIR}/system/include
    ${CMAKE_SOURCE_DIR}/system/libprivacy/include
    ${CMAKE_SOURCE_DIR}/system/libsecurity/include
    ${CMAKE_SOURCE_DIR}/system/libupdater/include
)

target_link_libraries(system_integration_manager
    pthread
    rt
)

# Privacy Manager Service
add_executable(privacy_manager
    privacy_manager.c
)

target_include_directories(privacy_manager PRIVATE
    ${CMAKE_SOURCE_DIR}/system/include
    ${CMAKE_SOURCE_DIR}/system/libprivacy/include
)

target_link_libraries(privacy_manager
    oaos_privacy
    pthread
)

# Security Manager Service
add_executable(security_manager
    security_manager.c
)

target_include_directories(security_manager PRIVATE
    ${CMAKE_SOURCE_DIR}/system/include
    ${CMAKE_SOURCE_DIR}/system/libsecurity/include
)

target_link_libraries(security_manager
    oaos_security
    pthread
)

# Update Manager Service
add_executable(update_manager
    update_manager.c
)

target_include_directories(update_manager PRIVATE
    ${CMAKE_SOURCE_DIR}/system/include
    ${CMAKE_SOURCE_DIR}/system/libupdater/include
)

target_link_libraries(update_manager
    oaos_update
    pthread
)

# Install services
install(TARGETS 
    system_integration_manager
    privacy_manager
    security_manager
    update_manager
    DESTINATION /system/services
)

# Install systemd service files if they exist
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/system_integration_manager.service")
    install(FILES system_integration_manager.service
            DESTINATION /etc/systemd/system)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/privacy_manager.service")
    install(FILES privacy_manager.service
            DESTINATION /etc/systemd/system)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/security_manager.service")
    install(FILES security_manager.service
            DESTINATION /etc/systemd/system)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/update_manager.service")
    install(FILES update_manager.service
            DESTINATION /etc/systemd/system)
endif()