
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
    src/ui/standings_view.c
    src/ui/team_detail_view.c

    # Competition synchronization
    src/sports/competition_sync.c

    # API Client
    src/api/api_client.c
    src/api/api_parser.c
    src/api/api_mappers.c

    # Team domain
    src/sports/team.c
    src/sports/team_repository.c
    src/sports/team_sync.c

    # Player domain
    src/sports/player.c
    src/sports/player_repository.c

    # Player synchronization
    src/sports/player_sync.c


    src/sports/match_sync.c

    src/sports/standing_repository.c

    src/api/api_standings_mapper.c

    src/sports/standing_sync.c

    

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



# ============================================================
# TESTING
# ============================================================

include(CTest)

if(BUILD_TESTING)

    function(add_futbolhub_test target)
        add_executable(${target} ${ARGN})

        target_include_directories(${target} PRIVATE
            ${CMAKE_SOURCE_DIR}/include
        )

        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
        )

        target_link_libraries(${target} PRIVATE
            PkgConfig::SQLITE3
            PkgConfig::CURL
            PkgConfig::JSONC
        )

        add_test(
            NAME ${target}
            COMMAND ${target}
        )
    endfunction()

    # API client
    add_futbolhub_test(test_api_client
        tests/test_api_client.c
        src/api/api_client.c
    )

    add_futbolhub_test(test_api_client_mock
        tests/test_api_client_mock.c
        src/api/api_client.c
    )

    # JSON parser
    add_futbolhub_test(test_api_parser
        tests/test_api_parser.c
        src/api/api_parser.c
    )

    # API mappers
    add_futbolhub_test(test_api_mappers
        tests/test_api_mappers.c
        src/api/api_mappers.c
    )

    # Competition seasons
    add_futbolhub_test(test_competition_season
        tests/test_competition_season.c
        src/sports/competition_repository.c
        src/sports/competition.c
        src/database/database.c
    )

    # Competition JSON synchronization
    add_futbolhub_test(test_competition_sync
        tests/test_competition_sync.c
        src/sports/competition_sync.c
        src/sports/competition_repository.c
        src/sports/competition.c
        src/database/provider_mapping_repository.c
        src/database/database.c
        src/api/api_client.c
        src/api/api_parser.c
        src/api/api_mappers.c
    )

    # HTTP refresh validation
    add_futbolhub_test(test_competition_refresh
        tests/test_competition_refresh.c
        src/sports/competition_sync.c
        src/sports/competition_repository.c
        src/sports/competition.c
        src/database/provider_mapping_repository.c
        src/database/database.c
        src/api/api_client.c
        src/api/api_parser.c
        src/api/api_mappers.c
    )

    # Batch synchronization
    add_futbolhub_test(test_competition_sync_batch
        tests/test_competition_sync_batch.c
        src/sports/competition_sync.c
        src/sports/competition_repository.c
        src/sports/competition.c
        src/database/provider_mapping_repository.c
        src/database/database.c
        src/api/api_client.c
        src/api/api_parser.c
        src/api/api_mappers.c
    )

    # Team repository
    add_futbolhub_test(test_team_repository
        tests/test_team_repository.c
        src/sports/team_repository.c
        src/database/database.c
    )

    # Team synchronization
    add_futbolhub_test(test_team_sync
        tests/test_team_sync.c
        src/sports/team_sync.c
        src/sports/team_repository.c
        src/database/provider_mapping_repository.c
        src/database/database.c
        src/api/api_client.c
        src/api/api_parser.c
        src/api/api_mappers.c
    )

    # Player repository
    add_futbolhub_test(test_player_repository
        tests/test_player_repository.c
        src/sports/player_repository.c
        src/database/database.c
    )

    # Player synchronization
    add_futbolhub_test(test_player_sync
        tests/test_player_sync.c
        src/sports/player_sync.c
        src/sports/player_repository.c
        src/database/provider_mapping_repository.c
        src/database/database.c
        src/api/api_client.c
        src/api/api_parser.c
        src/api/api_mappers.c
    )

    # Match synchronization
    add_futbolhub_test(test_match_sync
        tests/test_match_sync.c
        src/sports/match_sync.c
        src/sports/match_repository.c
        src/sports/match.c
        src/database/provider_mapping_repository.c
        src/database/database.c
        src/api/api_client.c
        src/api/api_parser.c
        src/api/api_mappers.c
    )

    # Standing repository
    add_futbolhub_test(test_standing_repository
        tests/test_standing_repository.c
        src/sports/standing_repository.c
        src/database/database.c
    )

    # API standings mapper
    add_futbolhub_test(test_api_standings_mapper
        tests/test_api_standings_mapper.c
        src/api/api_standings_mapper.c
    )

    # Standing synchronization
    add_futbolhub_test(test_standing_sync
        tests/test_standing_sync.c
        src/sports/standing_sync.c
        src/sports/standing_repository.c
        src/database/provider_mapping_repository.c
        src/database/database.c
        src/api/api_parser.c
        src/api/api_standings_mapper.c
        src/api/api_client.c
    )

endif()
