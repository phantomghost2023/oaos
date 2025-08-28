cmake_minimum_required(VERSION 3.16)
project(Phantomvpn)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OAOS REQUIRED)

add_executable(Phantomvpn
    main.cpp
    phantomvpn.cpp
)

target_link_libraries(Phantomvpn
    OAOS::Core
    OAOS::UI
)

install(TARGETS Phantomvpn
    RUNTIME DESTINATION bin
)
