
#include "database/database.h"
#include "database/provider_mapping_repository.h"
#include "sports/player_repository.h"
#include "sports/player_sync.h"

#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

#define CHECK(condition, message) do { \
    if (condition) { \
        printf("[OK] %s\n", message); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", message); \
        failed++; \
    } \
} while (0)

static int count_rows(Database *database, const char *sql)
{
    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return -1;
    }

    int count = -1;

    if (sqlite3_step(statement) == SQLITE_ROW) {
        count = sqlite3_column_int(statement, 0);
    }

    sqlite3_finalize(statement);

    return count;
}

int main(void)
{
    Database database = {0};

    CHECK(
        database_open(&database, ":memory:") == SQLITE_OK,
        "Abre base de datos temporal"
    );

    const char *schema =
        "PRAGMA foreign_keys = ON;"

        "CREATE TABLE countries ("
        "id INTEGER PRIMARY KEY,"
        "code TEXT NOT NULL UNIQUE,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE competitions ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE seasons ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL REFERENCES competitions(id),"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE teams ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE competition_teams ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL REFERENCES competitions(id),"
        "season_id INTEGER NOT NULL REFERENCES seasons(id),"
        "team_id INTEGER NOT NULL REFERENCES teams(id),"
        "UNIQUE(season_id, team_id)"
        ");"

        "CREATE TABLE players ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL,"
        "first_name TEXT,"
        "last_name TEXT,"
        "date_of_birth TEXT,"
        "nationality_id INTEGER REFERENCES countries(id),"
        "position TEXT,"
        "photo_url TEXT,"
        "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
        ");"

        "CREATE TABLE team_players ("
        "id INTEGER PRIMARY KEY,"
        "team_id INTEGER NOT NULL REFERENCES teams(id),"
        "player_id INTEGER NOT NULL REFERENCES players(id),"
        "season_id INTEGER REFERENCES seasons(id),"
        "shirt_number INTEGER,"
        "position TEXT,"
        "joined_at TEXT,"
        "left_at TEXT,"
        "UNIQUE(team_id, player_id, season_id)"
        ");"

        "CREATE TABLE provider_mappings ("
        "id INTEGER PRIMARY KEY,"
        "provider TEXT NOT NULL,"
        "entity_type TEXT NOT NULL,"
        "entity_id INTEGER NOT NULL,"
        "external_id TEXT NOT NULL,"
        "UNIQUE(provider, entity_type, external_id),"
        "UNIQUE(provider, entity_type, entity_id)"
        ");"

        "INSERT INTO competitions VALUES (1, 'Premier League');"
        "INSERT INTO seasons VALUES (100, 1, '2025');"
        "INSERT INTO teams VALUES (10, 'Arsenal');"

        "INSERT INTO competition_teams "
        "(competition_id, season_id, team_id) "
        "VALUES (1, 100, 10);"

        "INSERT INTO provider_mappings "
        "(provider, entity_type, entity_id, external_id) "
        "VALUES ('api-football', 'team', 10, '42');"

        "INSERT INTO countries VALUES (1, 'FR', 'France');";

    CHECK(
        database_execute(&database, schema) == SQLITE_OK,
        "Crea esquema y datos iniciales"
    );

    const char *json =
        "{"
        "\"get\":\"players/squads\","
        "\"parameters\":{\"team\":\"42\"},"
        "\"errors\":[],"
        "\"results\":1,"
        "\"paging\":{\"current\":1,\"total\":1},"
        "\"response\":[{"
            "\"team\":{"
                "\"id\":42,"
                "\"name\":\"Arsenal\""
            "},"
            "\"players\":["
                "{"
                    "\"id\":276,"
                    "\"name\":\"Kylian Mbappe\","
                    "\"firstname\":\"Kylian\","
                    "\"lastname\":\"Mbappe\","
                    "\"number\":7,"
                    "\"position\":\"Attacker\","
                    "\"photo\":\"https://example.com/mbappe.png\""
                "},"
                "{"
                    "\"id\":300,"
                    "\"name\":\"Player Example\","
                    "\"firstname\":\"Player\","
                    "\"lastname\":\"Example\","
                    "\"number\":10,"
                    "\"position\":\"Midfielder\","
                    "\"photo\":\"https://example.com/player.png\""
                "}"
            "]"
        "}]"
        "}";

    PlayerSyncStats stats = {0};

    int result = player_sync_apply_json(
        &database,
        "api-football",
        10,
        100,
        json,
        &stats
    );

    CHECK(result == SQLITE_OK, "Importa plantilla desde JSON");
    CHECK(stats.received == 2, "Detecta dos jugadores");
    CHECK(stats.created == 2, "Crea dos jugadores");
    CHECK(stats.updated == 0, "No actualiza en primera importación");
    CHECK(stats.linked == 2, "Relaciona jugadores con equipo y temporada");

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM players") == 2,
        "Guarda dos jugadores"
    );

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM team_players") == 2,
        "Guarda dos relaciones de plantilla"
    );

    CHECK(
        count_rows(
            &database,
            "SELECT COUNT(*) FROM provider_mappings "
            "WHERE entity_type='player' AND provider='api-football'"
        ) == 2,
        "Guarda identificadores externos"
    );

    Player players[4] = {0};

    size_t total = player_repository_get_by_team(
        &database,
        10,
        100,
        players,
        4
    );

    CHECK(total == 2, "Consulta plantilla importada");

    int found_mbappe = 0;

    for (size_t i = 0; i < total; i++) {
        if (strcmp(players[i].name, "Kylian Mbappe") == 0 &&
            strcmp(players[i].position, "Attacker") == 0) {
            found_mbappe = 1;
        }
    }

    CHECK(found_mbappe, "Guarda datos del jugador correctamente");

    memset(&stats, 0, sizeof(stats));

    result = player_sync_apply_json(
        &database,
        "api-football",
        10,
        100,
        json,
        &stats
    );

    CHECK(result == SQLITE_OK, "Permite sincronizar nuevamente");
    CHECK(stats.created == 0, "No duplica jugadores");
    CHECK(stats.updated == 2, "Actualiza jugadores existentes");

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM players") == 2,
        "Mantiene dos jugadores"
    );

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM team_players") == 2,
        "No duplica relaciones de plantilla"
    );

    CHECK(
        player_sync_apply_json(
            &database,
            "api-football",
            10,
            999,
            json,
            &stats
        ) == SQLITE_NOTFOUND,
        "Rechaza temporada sin relación con el equipo"
    );

    CHECK(
        player_sync_apply_json(
            &database,
            "api-football",
            10,
            100,
            "{ JSON INVALIDO",
            &stats
        ) != SQLITE_OK,
        "Rechaza JSON inválido"
    );

    const char *invalid_player_json =
        "{"
        "\"errors\":[],"
        "\"results\":1,"
        "\"response\":[{"
            "\"team\":{\"id\":42},"
            "\"players\":["
                "{\"id\":900,\"name\":\"Valid Player\",\"number\":5},"
                "{\"id\":901,\"number\":6}"
            "]"
        "}]"
        "}";

    int previous_count = count_rows(
        &database,
        "SELECT COUNT(*) FROM players"
    );

    result = player_sync_apply_json(
        &database,
        "api-football",
        10,
        100,
        invalid_player_json,
        &stats
    );

    CHECK(result != SQLITE_OK, "Rechaza jugador sin nombre");

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM players") ==
        previous_count,
        "Revierte importación cuando encuentra un jugador inválido"
    );

    CHECK(
        count_rows(
            &database,
            "SELECT COUNT(*) FROM provider_mappings "
            "WHERE external_id='900' AND entity_type='player'"
        ) == 0,
        "Revierte también los identificadores externos"
    );

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
