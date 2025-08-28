# Test suite configuration

enable_testing()

# Unit tests
add_subdirectory(unit)

# Integration tests
add_subdirectory(integration)

# Performance tests
add_subdirectory(performance)

# Security tests
add_subdirectory(security)