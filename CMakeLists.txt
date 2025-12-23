cmake_minimum_required(VERSION 3.16)
project(The_Game_Of_Dev LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(The_Game_Of_Dev
    src/main.cpp
)

# Echo server использует POSIX-заголовки (arpa/inet.h и т.п.), поэтому собираем только на Linux/Unix
if(UNIX)
    add_executable(echo_server
        src/echo_server.cpp
    )
endif()
