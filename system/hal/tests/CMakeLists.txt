# HAL tests

add_executable(test_hal_core
    test_hal_core.c
)

target_link_libraries(test_hal_core
    oaos_hal
)

add_test(NAME hal_core_test COMMAND test_hal_core)