# Init system

# Init library
add_library(oaos_init SHARED
    src/init_core.c
    src/init_recovery.c
)

target_include_directories(oaos_init PUBLIC
    include
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/system/include
)

target_link_libraries(oaos_init
    pthread
)

# Init executable (PID 1)
add_executable(oaos_init_main
    src/init_main.c
)

target_link_libraries(oaos_init_main
    oaos_init
    oaos_hal
)

# Install init system
install(TARGETS oaos_init
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib)

install(TARGETS oaos_init_main
        RUNTIME DESTINATION bin
        RENAME init)

install(DIRECTORY include/oaos/
        DESTINATION include/oaos
        FILES_MATCHING PATTERN "*.h")

# Init tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()