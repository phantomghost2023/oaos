# Hardware Abstraction Layer (HAL)

# HAL core library
add_library(oaos_hal SHARED
    src/hal_core.c
    src/hal_power.c
)

target_include_directories(oaos_hal PUBLIC
    include
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(oaos_hal
    pthread
)

# HAL plugin architecture support
add_library(oaos_hal_plugin INTERFACE)
target_include_directories(oaos_hal_plugin INTERFACE
    include
    ${CMAKE_SOURCE_DIR}/include
)

# Install HAL library and headers
install(TARGETS oaos_hal
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib)

install(DIRECTORY include/oaos/
        DESTINATION include/oaos
        FILES_MATCHING PATTERN "*.h")

# HAL test utilities
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()