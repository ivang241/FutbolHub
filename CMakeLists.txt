cmake_minimum_required(VERSION 3.20)

project(FutbolHub
    VERSION 1.0.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)

add_executable(FutbolHub
    src/main.c
)

target_link_libraries(FutbolHub PRIVATE
    PkgConfig::GTK4
)

target_compile_options(FutbolHub PRIVATE
    -Wall
    -Wextra
)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})
