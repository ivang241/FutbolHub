
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "database/database.h"
#include "database/provider_mapping_repository.h"

#include "sports/match.h"
#include "sports/match_repository.h"
#include "sports/match_sync.h"

#define CHECK(condition, description) do { \
    if (condition) { \
        printf("[OK] %s\n", description); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", description); \
        failed++; \
    } \
} while (0)

static int passed = 0;
static int failed = 0;

static const char *valid_json =
"{"
"\"get\":\"fixtures\","
"\"errors\":[],"
"\"results\":2,"
"\"paging\":{\"current\":1,\"total\":1},"
"\"response\":["
"{"
"\"fixture\":{"
"\"id\":10001,"
"\"date\":\"2026-12-30T20:00:00+00:00\","
"\"status\":{\"short\":\"FT\"},"
"\"venue\":{\"name\":\"Estadio 1\"}"
"},"
"\"league\":{\"id\":39,\"season\":2026},"
"\"teams\":{"
"\"home\":{\"id\":33},"
"\"away\":{\"id\":42}"
"},"
"\"goals\":{\"home\":2,\"away\":1}"
"},"
"{"
"\"fixture\":{"
"\"id\":10002,"
"\"date\":\"2026-12-31T18:00:00+00:00\","
"\"status\":{\"short\":\"NS\"},"
"\"venue\":{\"name\":\"Estadio 2\"}"
"},"
"\"league\":{\"id\":39,\"season\":2026},"
"\"teams\":{"
"\"home\":{\"id\":42},"
"\"away\":{\"id\":33}"
"},"
"\"goals\":{\"home\":null,\"away\":null}"
"}"
"]"
"}";

static const char *updated_json =
"{"
"\"errors\":[],"
"\"results\":1,"
"\"response\":["
"{"
"\"fixture\":{"
"\"id\":10001,"
"\"date\":\"2026-12-30T20:00:00+00:00\","
"\"status\":{\"short\":\"FT\"},"
"\"venue\":{\"name\":\"Estadio 1\"}"
"},"
"\"league\":{\"id\":39,\"season\":2026},"
"\"teams\":{"
"\"home\":{\"id\":33},"
"\"away\":{\"id\":42}"
"},"
"\"goals\":{\"home\":3,\"away\":1}"
"}"
"]"
"}";

static const char *unknown_team_json =
"{"
"\"errors\":[],"
"\"results\":1,"
"\"response\":["
"{"
"\"fixture\":{"
"\"id\":10003,"
"\"date\":\"2026-12-31T20:00:00+00:00\","
"\"status\":{\"short\":\"NS\"}"
"},"
"\"league\":{\"id\":39,\"season\":2026},"
"\"teams\":{"
"\"home\":{\"id\":99999},"
"\"away\":{\"id\":42}"
"},"
"\"goals\":{\"home\":null,\"away\":null}"
"}"
"]"
"}";

static const char *invalid_after_valid_json =
"{"
"\"errors\":[],"
"\"results\":2,"
"\"response\":["
"{"
"\"fixture\":{"
"\"id\":10004,"
"\"date\":\"2026-12-31T20:00:00+00:00\","
"\"status\":{\"short\":\"NS\"}"
"},"
"\"league\":{\"id\":39,\"season\":2026},"
"\"teams\":{"
"\"home\":{\"id\":33},"
"\"away\":{\"id\":42}"
"},"
"\"goals\":{\"home\":null,\"away\":null}"
"},"
"{\"fixture\":{}}"
"]"
"}";

static int create_test_schema(Database *database)
{
    const char *sql =
        "PRAGMA foreign_keys = ON;"

        "CREATE TABLE competitions ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE seasons ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL "
        "REFERENCES competitions(id),"
        "name TEXT NOT NULL,"
        "UNIQUE(competition_id,name)"
        ");"

        "CREATE TABLE teams ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE matches ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL "
        "REFERENCES competitions(id),"
        "season_id INTEGER REFERENCES seasons(id),"
        "matchday_id INTEGER,"
        "home_team_id INTEGER NOT NULL "
        "REFERENCES teams(id),"
        "away_team_id INTEGER NOT NULL "
        "REFERENCES teams(id),"
        "match_date TEXT NOT NULL,"
        "start_time TEXT,"
        "home_score INTEGER,"
        "away_score INTEGER,"
        "status INTEGER NOT NULL DEFAULT 0,"
        "venue TEXT,"
        "provider TEXT,"
        "CHECK(home_team_id <> away_team_id)"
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

        "INSERT INTO competitions(id,name) "
        "VALUES(1,'Premier League');"

        "INSERT INTO seasons(id,competition_id,name) "
        "VALUES(10,1,'2026');"

        "INSERT INTO teams(id,name) VALUES"
        "(100,'Manchester United'),"
        "(200,'Arsenal');"

        "INSERT INTO provider_mappings"
        "(provider,entity_type,entity_id,external_id) VALUES"
        "('api-football','competition',1,'39'),"
        "('api-football','team',100,'33'),"
        "('api-football','team',200,'42');";

    return database_execute(database, sql);
}

static int count_matches(Database *database)
{
    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        "SELECT COUNT(*) FROM matches;",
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

static int count_match_mappings(Database *database)
{
    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        "SELECT COUNT(*) FROM provider_mappings "
        "WHERE entity_type = 'match';",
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
    printf(" FUTBOLHUB - MATCH SYNC TEST\n");
    printf("====================================\n\n");

    Database database = {0};

    CHECK(
        database_open(&database, ":memory:") == SQLITE_OK,
        "Abre base de datos temporal"
    );

    if (database.connection == NULL) {
        return EXIT_FAILURE;
    }

    CHECK(
        create_test_schema(&database) == SQLITE_OK,
        "Crea esquema y datos iniciales"
    );

    MatchSyncStats stats = {0};

    int result = match_sync_apply_json(
        &database,
        "api-football",
        valid_json,
        &stats
    );

    CHECK(
        result == SQLITE_OK,
        "Importa partidos desde JSON"
    );

    CHECK(
        stats.received == 2 &&
        stats.created == 2 &&
        stats.updated == 0,
        "Crea dos partidos nuevos"
    );

    CHECK(
        count_matches(&database) == 2,
        "Guarda dos partidos en SQLite"
    );

    CHECK(
        count_match_mappings(&database) == 2,
        "Guarda identificadores externos"
    );

    Match matches[10] = {0};

    size_t count = match_repository_get_all_db(
        &database,
        matches,
        10
    );

    CHECK(
        count == 2,
        "Consulta los dos partidos guardados"
    );

    Match first = {0};

    result = match_repository_get_by_id_db(
        &database,
        1,
        &first
    );

    CHECK(
        result == SQLITE_OK &&
        first.home_team_id == 100 &&
        first.away_team_id == 200,
        "Relaciona correctamente los equipos"
    );

    CHECK(
        first.home_score == 2 &&
        first.away_score == 1 &&
        first.status == MATCH_FINISHED,
        "Guarda el marcador y estado"
    );

    Match second = {0};

    result = match_repository_get_by_id_db(
        &database,
        2,
        &second
    );

    CHECK(
        result == SQLITE_OK &&
        second.status == MATCH_SCHEDULED,
        "Guarda partido pendiente"
    );

    CHECK(
        second.start_time[0] != '\0',
        "Guarda hora de inicio"
    );

    result = match_sync_apply_json(
        &database,
        "api-football",
        valid_json,
        &stats
    );

    CHECK(
        result == SQLITE_OK &&
        stats.created == 0 &&
        stats.updated == 2,
        "No duplica partidos existentes"
    );

    CHECK(
        count_matches(&database) == 2,
        "Mantiene dos partidos tras sincronizar de nuevo"
    );

    result = match_sync_apply_json(
        &database,
        "api-football",
        updated_json,
        &stats
    );

    CHECK(
        result == SQLITE_OK &&
        stats.updated == 1,
        "Actualiza partido existente"
    );

    result = match_repository_get_by_id_db(
        &database,
        1,
        &first
    );

    CHECK(
        result == SQLITE_OK &&
        first.home_score == 3 &&
        first.away_score == 1,
        "Actualiza el marcador correctamente"
    );

    result = match_sync_apply_json(
        &database,
        "api-football",
        unknown_team_json,
        &stats
    );

    CHECK(
        result != SQLITE_OK,
        "Rechaza equipo sin identificador interno"
    );

    CHECK(
        count_matches(&database) == 2,
        "No guarda partidos con equipos desconocidos"
    );

    result = match_sync_apply_json(
        &database,
        "api-football",
        invalid_after_valid_json,
        &stats
    );

    CHECK(
        result != SQLITE_OK,
        "Detecta partido inválido"
    );

    CHECK(
        count_matches(&database) == 2,
        "Revierte toda la transacción ante datos inválidos"
    );

    CHECK(
        count_match_mappings(&database) == 2,
        "No deja identificadores huérfanos"
    );

    result = match_sync_apply_json(
        &database,
        "api-football",
        "{ JSON INVALIDO",
        &stats
    );

    CHECK(
        result != SQLITE_OK,
        "Rechaza JSON mal formado"
    );

    CHECK(
        count_matches(&database) == 2,
        "Mantiene la base de datos tras JSON inválido"
    );

    database_close(&database);

    printf("\n====================================\n");
    printf("Resultados: %d correctas, %d fallidas.\n",
        passed, failed);
    printf("====================================\n");

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
