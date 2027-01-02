
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sqlite3.h>

#include "database/database.h"
#include "database/provider_mapping_repository.h"

#include "sports/standing.h"
#include "sports/standing_repository.h"
#include "sports/standing_sync.h"

static int passed = 0;
static int failed = 0;

#define CHECK(condition, description) do { \
    if (condition) { \
        printf("[OK] %s\n", description); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", description); \
        failed++; \
    } \
} while (0)

static const char *valid_json =
"{"
"\"errors\":[],"
"\"results\":1,"
"\"response\":[{"
"\"league\":{"
"\"id\":39,"
"\"season\":2025,"
"\"standings\":[["
"{"
"\"rank\":1,"
"\"team\":{\"id\":42,\"name\":\"Arsenal\"},"
"\"points\":75,"
"\"goalsDiff\":35,"
"\"all\":{"
"\"played\":30,\"win\":23,\"draw\":6,\"lose\":1,"
"\"goals\":{\"for\":70,\"against\":35}"
"}"
"},"
"{"
"\"rank\":2,"
"\"team\":{\"id\":33,\"name\":\"Manchester United\"},"
"\"points\":60,"
"\"goalsDiff\":12,"
"\"all\":{"
"\"played\":30,\"win\":18,\"draw\":6,\"lose\":6,"
"\"goals\":{\"for\":55,\"against\":43}"
"}"
"}"
"]]"
"}"
"}]"
"}";

static const char *updated_json =
"{"
"\"errors\":[],"
"\"results\":1,"
"\"response\":[{"
"\"league\":{"
"\"id\":39,"
"\"season\":2025,"
"\"standings\":[["
"{"
"\"rank\":1,"
"\"team\":{\"id\":42,\"name\":\"Arsenal\"},"
"\"points\":78,"
"\"goalsDiff\":38,"
"\"all\":{"
"\"played\":31,\"win\":24,\"draw\":6,\"lose\":1,"
"\"goals\":{\"for\":74,\"against\":36}"
"}"
"},"
"{"
"\"rank\":2,"
"\"team\":{\"id\":33,\"name\":\"Manchester United\"},"
"\"points\":63,"
"\"goalsDiff\":14,"
"\"all\":{"
"\"played\":31,\"win\":19,\"draw\":6,\"lose\":6,"
"\"goals\":{\"for\":58,\"against\":44}"
"}"
"}"
"]]"
"}"
"}]"
"}";

static const char *unknown_team_json =
"{"
"\"errors\":[],"
"\"results\":1,"
"\"response\":[{"
"\"league\":{"
"\"id\":39,"
"\"season\":2025,"
"\"standings\":[["
"{"
"\"rank\":1,"
"\"team\":{\"id\":99999,\"name\":\"Unknown FC\"},"
"\"points\":10,"
"\"goalsDiff\":0,"
"\"all\":{"
"\"played\":2,\"win\":1,\"draw\":1,\"lose\":0,"
"\"goals\":{\"for\":2,\"against\":2}"
"}"
"}"
"]]"
"}"
"}]"
"}";

static int setup_database(Database *database)
{
    const char *schema =
        "PRAGMA foreign_keys = ON;"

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

        "CREATE TABLE provider_mappings ("
        "id INTEGER PRIMARY KEY,"
        "provider TEXT NOT NULL,"
        "entity_type TEXT NOT NULL,"
        "entity_id INTEGER NOT NULL,"
        "external_id TEXT NOT NULL,"
        "UNIQUE(provider,entity_type,external_id),"
        "UNIQUE(provider,entity_type,entity_id)"
        ");"

        "CREATE TABLE standings ("
        "id INTEGER PRIMARY KEY,"
        "season_id INTEGER NOT NULL REFERENCES seasons(id) "
        "ON DELETE CASCADE,"
        "team_id INTEGER NOT NULL REFERENCES teams(id) "
        "ON DELETE CASCADE,"
        "position INTEGER NOT NULL,"
        "played INTEGER NOT NULL DEFAULT 0,"
        "won INTEGER NOT NULL DEFAULT 0,"
        "drawn INTEGER NOT NULL DEFAULT 0,"
        "lost INTEGER NOT NULL DEFAULT 0,"
        "goals_for INTEGER NOT NULL DEFAULT 0,"
        "goals_against INTEGER NOT NULL DEFAULT 0,"
        "goal_difference INTEGER NOT NULL DEFAULT 0,"
        "points INTEGER NOT NULL DEFAULT 0,"
        "updated_at TEXT,"
        "UNIQUE(season_id,team_id)"
        ");"

        "INSERT INTO competitions VALUES(1,'Premier League');"
        "INSERT INTO seasons VALUES(100,1,'2025');"
        "INSERT INTO teams VALUES"
        "(10,'Arsenal'),"
        "(20,'Manchester United');";

    int result = database_open(database, ":memory:");

    if (result != SQLITE_OK) {
        return result;
    }

    result = database_execute(database, schema);

    if (result != SQLITE_OK) {
        return result;
    }

    ProviderMapping mapping = {0};

    snprintf(mapping.provider, sizeof(mapping.provider), "api-football");
    snprintf(mapping.entity_type, sizeof(mapping.entity_type), "competition");
    mapping.entity_id = 1;
    snprintf(mapping.external_id, sizeof(mapping.external_id), "39");

    result = provider_mapping_repository_save(database, &mapping);

    if (result != SQLITE_OK) {
        return result;
    }

    memset(&mapping, 0, sizeof(mapping));

    snprintf(mapping.provider, sizeof(mapping.provider), "api-football");
    snprintf(mapping.entity_type, sizeof(mapping.entity_type), "team");
    mapping.entity_id = 10;
    snprintf(mapping.external_id, sizeof(mapping.external_id), "42");

    result = provider_mapping_repository_save(database, &mapping);

    if (result != SQLITE_OK) {
        return result;
    }

    memset(&mapping, 0, sizeof(mapping));

    snprintf(mapping.provider, sizeof(mapping.provider), "api-football");
    snprintf(mapping.entity_type, sizeof(mapping.entity_type), "team");
    mapping.entity_id = 20;
    snprintf(mapping.external_id, sizeof(mapping.external_id), "33");

    return provider_mapping_repository_save(database, &mapping);
}

static int count_standings(Database *database)
{
    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        "SELECT COUNT(*) FROM standings WHERE season_id = 100;",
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
    printf("\n====================================\n");
    printf(" FUTBOLHUB - STANDING SYNC TEST\n");
    printf("====================================\n\n");

    Database database = {0};

    int setup_result = setup_database(&database);

    CHECK(
        setup_result == SQLITE_OK &&
        database_get_connection(&database) != NULL,
        "Inicializa SQLite y datos de prueba"
    );

    if (setup_result != SQLITE_OK) {
        database_close(&database);
        return EXIT_FAILURE;
    }

    StandingSyncStats stats = {0};

    int result = standing_sync_apply_json(
        &database,
        "api-football",
        1,
        100,
        valid_json,
        &stats
    );

    printf(
    "\n[DEBUG] standing_sync_apply_json = %d (%s)\n",
    result,
    sqlite3_errmsg(database_get_connection(&database))
);

    CHECK(
        result == SQLITE_OK,
        "Importa clasificacion correctamente"
    );

    CHECK(
        stats.received == 2 && stats.saved == 2,
        "Procesa y guarda dos equipos"
    );

    CHECK(
        count_standings(&database) == 2,
        "Guarda dos posiciones en SQLite"
    );

    Standing arsenal = {0};

    result = standing_repository_get_by_team(
        &database,
        100,
        10,
        &arsenal
    );

    CHECK(
        result == SQLITE_OK &&
        arsenal.position == 1 &&
        arsenal.points == 75,
        "Guarda correctamente la posicion del Arsenal"
    );

    CHECK(
        arsenal.played == 30 &&
        arsenal.won == 23 &&
        arsenal.drawn == 6 &&
        arsenal.lost == 1,
        "Guarda las estadisticas del Arsenal"
    );

    result = standing_sync_apply_json(
        &database,
        "api-football",
        1,
        100,
        updated_json,
        &stats
    );

    CHECK(
        result == SQLITE_OK &&
        stats.saved == 2,
        "Actualiza clasificacion existente"
    );

    CHECK(
        count_standings(&database) == 2,
        "No duplica equipos al actualizar"
    );

    result = standing_repository_get_by_team(
        &database,
        100,
        10,
        &arsenal
    );

    CHECK(
        result == SQLITE_OK &&
        arsenal.points == 78 &&
        arsenal.played == 31,
        "Actualiza puntos y partidos jugados"
    );

    result = standing_sync_apply_json(
        &database,
        "api-football",
        1,
        100,
        unknown_team_json,
        &stats
    );

    CHECK(
        result != SQLITE_OK,
        "Rechaza equipo sin correspondencia local"
    );

    CHECK(
        count_standings(&database) == 2,
        "Conserva clasificacion anterior ante equipo desconocido"
    );

    result = standing_sync_apply_json(
        &database,
        "api-football",
        1,
        100,
        "{ JSON INVALIDO",
        &stats
    );

    CHECK(
        result != SQLITE_OK,
        "Rechaza JSON mal formado"
    );

    CHECK(
        count_standings(&database) == 2,
        "Conserva datos ante JSON invalido"
    );

    result = standing_sync_apply_json(
        &database,
        "api-football",
        1,
        999,
        valid_json,
        &stats
    );

    CHECK(
        result != SQLITE_OK,
        "Rechaza temporada inexistente"
    );

    result = standing_sync_apply_json(
        &database,
        "api-football",
        999,
        100,
        valid_json,
        &stats
    );

    CHECK(
        result != SQLITE_OK,
        "Rechaza competicion sin correspondencia"
    );

    CHECK(
        count_standings(&database) == 2,
        "Mantiene integridad tras los errores"
    );

    database_close(&database);

    printf("\n====================================\n");
    printf("Resultados: %d correctas, %d fallidas.\n",
           passed, failed);
    printf("====================================\n");

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
