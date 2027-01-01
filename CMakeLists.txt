
cmake_minimum_required(VERSION 3.20)

project(FutbolHub
    VERSION 0.3.0
    DESCRIPTION "Native football streaming research application"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)
pkg_check_modules(SQLITE3 REQUIRED IMPORTED_TARGET sqlite3)
pkg_check_modules(CURL REQUIRED IMPORTED_TARGET libcurl)
pkg_check_modules(JSONC REQUIRED IMPORTED_TARGET json-c)

add_executable(FutbolHub
    src/main.c

    # Database
    src/database/database.c
    src/database/database_migrations.c
    src/database/provider_mapping_repository.c

    # Core sports
    src/sports/match.c
    src/sports/match_repository.c

    # Country domain
    src/sports/country.c
    src/sports/country_repository.c

    # Competition domain
    src/sports/competition.c
    src/sports/competition_repository.c

    # UI
    src/ui/window.c
    src/ui/sidebar.c
    src/ui/home_view.c
    src/ui/match_card.c
    src/ui/topbar.c
    src/ui/live_view.c
    src/ui/search_view.c
    src/ui/calendar_view.c
    src/ui/competitions_view.c
    src/ui/scroll_view.c
    src/ui/competition_detail_view.c

    # Competition synchronization
    src/sports/competition_sync.c

    # API Client
    src/api/api_client.c
    src/api/api_parser.c

)

target_include_directories(FutbolHub PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_compile_definitions(FutbolHub PRIVATE
    FUTBOLHUB_MIGRATIONS_DIR="${CMAKE_SOURCE_DIR}/database/migrations"
)

target_link_libraries(FutbolHub PRIVATE
    PkgConfig::GTK4
    PkgConfig::SQLITE3
    PkgConfig::CURL
    PkgConfig::JSONC
)

target_compile_options(FutbolHub PRIVATE
    -Wall
    -Wextra
)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})
file(COPY database DESTINATION ${CMAKE_BINARY_DIR})
