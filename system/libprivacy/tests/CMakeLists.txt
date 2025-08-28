# Privacy system tests

add_executable(test_privacy
    test_privacy.c
)

target_link_libraries(test_privacy
    oaos_privacy
)

add_test(NAME privacy_test COMMAND test_privacy)