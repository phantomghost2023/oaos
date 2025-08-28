# System services and core components

# Add existing subdirectories
add_subdirectory(hal)
add_subdirectory(init)
add_subdirectory(libprivacy)
add_subdirectory(services)

# TODO: Add these as they are implemented
add_subdirectory(compatibility)
add_subdirectory(libsecurity)
add_subdirectory(libupdater)
add_subdirectory(microg)
add_subdirectory(package_manager)
add_subdirectory(ui_framework)
add_subdirectory(native_api)
add_subdirectory(launcher)
add_subdirectory(settings)
add_subdirectory(file_manager)
add_subdirectory(migration_tools)
add_subdirectory(backup)
add_subdirectory(performance)

# Install system configuration (when configs directory exists)
# install(DIRECTORY configs/ DESTINATION etc/oaos)