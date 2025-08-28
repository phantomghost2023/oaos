# Init system tests

add_executable(test_init
    test_init.c
)

target_link_libraries(test_init
    oaos_init
)

add_test(NAME init_test COMMAND test_init)