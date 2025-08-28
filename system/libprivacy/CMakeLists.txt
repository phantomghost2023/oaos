# Privacy Management Library

find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)

# Privacy library
add_library(oaos_privacy SHARED
    src/privacy_core.c
    src/privacy_dashboard.c
    src/privacy_utils.c
)

target_include_directories(oaos_privacy PUBLIC
    include
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/system/include
)

target_link_libraries(oaos_privacy
    ${SQLITE3_LIBRARIES}
    pthread
)

target_compile_options(oaos_privacy PRIVATE ${SQLITE3_CFLAGS_OTHER})

# Install privacy library and headers
install(TARGETS oaos_privacy
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib)

install(DIRECTORY include/oaos/
        DESTINATION include/oaos
        FILES_MATCHING PATTERN "*.h")

# Privacy tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()