
#include "database/database.h"
#include "database/provider_mapping_repository.h"
#include "sports/team_repository.h"
#include "sports/team_sync.h"

#include <stdio.h>
#include <string.h>
#include <sqlite3.h>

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
    int count = -1;

    if (sqlite3_prepare_v2(
            database_get_connection(database),
            sql, -1, &statement, NULL) != SQLITE_OK) {
        return -1;
    }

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
        "name TEXT NOT NULL,"
        "flag TEXT,"
        "region INTEGER NOT NULL,"
        "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
        ");"

        "CREATE TABLE competitions ("
        "id INTEGER PRIMARY KEY,"
        "country_id INTEGER REFERENCES countries(id),"
        "name TEXT NOT NULL,"
        "type INTEGER NOT NULL,"
        "division INTEGER NOT NULL DEFAULT 0,"
        "status INTEGER NOT NULL DEFAULT 1,"
        "provider TEXT"
        ");"

        "CREATE TABLE seasons ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL REFERENCES competitions(id),"
        "name TEXT NOT NULL,"
        "start_date TEXT,"
        "end_date TEXT,"
        "is_current INTEGER NOT NULL DEFAULT 0,"
        "UNIQUE(competition_id, name)"
        ");"

        "CREATE TABLE teams ("
        "id INTEGER PRIMARY KEY,"
        "country_id INTEGER REFERENCES countries(id),"
        "name TEXT NOT NULL,"
        "short_name TEXT,"
        "code TEXT,"
        "logo_url TEXT,"
        "founded INTEGER,"
        "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
        ");"

        "CREATE TABLE competition_teams ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL REFERENCES competitions(id),"
        "season_id INTEGER NOT NULL REFERENCES seasons(id),"
        "team_id INTEGER NOT NULL REFERENCES teams(id),"
        "UNIQUE(season_id, team_id)"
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

        "INSERT INTO countries (code, name, region) "
        "VALUES ('GB', 'England', 2);"

        "INSERT INTO competitions (id, name, type) "
        "VALUES (6, 'Premier League', 1);"

        "INSERT INTO seasons (id, competition_id, name, is_current) "
        "VALUES (101, 6, '2025', 1);"

        "INSERT INTO provider_mappings "
        "(provider, entity_type, entity_id, external_id) "
        "VALUES ('api-football', 'competition', 6, '39');";

    CHECK(
        database_execute(&database, schema) == SQLITE_OK,
        "Crea esquema y datos iniciales"
    );

    const char *json =
        "{"
        "\"get\":\"teams\","
        "\"parameters\":{\"league\":\"39\",\"season\":\"2025\"},"
        "\"errors\":[],"
        "\"results\":2,"
        "\"paging\":{\"current\":1,\"total\":1},"
        "\"response\":["
            "{"
                "\"team\":{"
                    "\"id\":33,"
                    "\"name\":\"Manchester United\","
                    "\"code\":\"MUN\","
                    "\"country\":\"England\","
                    "\"founded\":1878,"
                    "\"logo\":\"https://example.com/manutd.png\""
                "},"
                "\"venue\":{}"
            "},"
            "{"
                "\"team\":{"
                    "\"id\":42,"
                    "\"name\":\"Arsenal\","
                    "\"code\":\"ARS\","
                    "\"country\":\"England\","
                    "\"founded\":1886,"
                    "\"logo\":\"https://example.com/arsenal.png\""
                "},"
                "\"venue\":{}"
            "}"
        "]"
        "}";

    TeamSyncStats stats = {0};

    int result = team_sync_apply_json(
        &database,
        "api-football",
        6,
        101,
        json,
        &stats
    );

    CHECK(result == SQLITE_OK, "Importa equipos desde JSON");
    CHECK(stats.received == 2, "Detecta dos equipos recibidos");
    CHECK(stats.created == 2, "Crea dos equipos nuevos");
    CHECK(stats.updated == 0, "No actualiza equipos en primera importación");
    CHECK(stats.linked == 2, "Relaciona los dos equipos con la temporada");

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM teams") == 2,
        "Guarda dos equipos en SQLite"
    );

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM competition_teams") == 2,
        "Guarda las relaciones de competición"
    );

    CHECK(
        count_rows(
            &database,
            "SELECT COUNT(*) FROM provider_mappings "
            "WHERE provider='api-football' AND entity_type='team'"
        ) == 2,
        "Guarda los identificadores externos de los equipos"
    );

    Team teams[4] = {0};
    size_t team_count = team_repository_get_all(
        &database, teams, 4
    );

    int found_manchester = 0;
    int found_arsenal = 0;

    for (size_t i = 0; i < team_count; i++) {
        if (strcmp(teams[i].name, "Manchester United") == 0 &&
            strcmp(teams[i].country_code, "GB") == 0) {
            found_manchester = 1;
        }

        if (strcmp(teams[i].name, "Arsenal") == 0 &&
            strcmp(teams[i].country_code, "GB") == 0) {
            found_arsenal = 1;
        }
    }

    CHECK(found_manchester, "Guarda Manchester United con país correcto");
    CHECK(found_arsenal, "Guarda Arsenal con país correcto");

    memset(&stats, 0, sizeof(stats));

    result = team_sync_apply_json(
        &database,
        "api-football",
        6,
        101,
        json,
        &stats
    );

    CHECK(result == SQLITE_OK, "Permite sincronizar los mismos equipos");
    CHECK(stats.created == 0, "No duplica equipos existentes");
    CHECK(stats.updated == 2, "Actualiza los dos equipos existentes");

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM teams") == 2,
        "Mantiene dos equipos después de la segunda sincronización"
    );

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM competition_teams") == 2,
        "No duplica relaciones con la temporada"
    );

    memset(&stats, 0, sizeof(stats));

result = team_sync_apply_json(
    &database,
    "api-football",
    6,
    999,
    json,
    &stats
);

CHECK(
    result == SQLITE_NOTFOUND,
    "Rechaza una temporada que no pertenece a la competición"
);

    memset(&stats, 0, sizeof(stats));

result = team_sync_apply_json(
    &database,
    "api-football",
    999,
    101,
    json,
    &stats
);

CHECK(
    result == SQLITE_NOTFOUND,
    "Rechaza una competición sin correspondencia válida"
);

    const char *invalid_json =
        "{ \"errors\": [], \"results\": 1, \"response\": ["
        "{ \"team\": { \"id\": 77 } }"
        "] }";

    int previous_count = count_rows(
        &database, "SELECT COUNT(*) FROM teams"
    );

    result = team_sync_apply_json(
        &database,
        "api-football",
        6,
        101,
        invalid_json,
        NULL
    );

    CHECK(result != SQLITE_OK, "Rechaza un equipo con datos obligatorios incompletos");

    CHECK(
        count_rows(&database, "SELECT COUNT(*) FROM teams") == previous_count,
        "Revierte la transacción cuando encuentra datos inválidos"
    );

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
