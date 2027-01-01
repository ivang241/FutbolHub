
#include "database/database.h"
#include "database/provider_mapping_repository.h"
#include "sports/competition_repository.h"
#include "sports/competition_sync.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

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

static const char *valid_json =
    "{"
    "\"get\":\"leagues\","
    "\"parameters\":{\"id\":\"39\"},"
    "\"errors\":{},"
    "\"results\":1,"
    "\"paging\":{\"current\":1,\"total\":1},"
    "\"response\":[{"
        "\"league\":{"
            "\"id\":39,"
            "\"name\":\"Premier League\","
            "\"type\":\"League\""
        "},"
        "\"country\":{"
            "\"name\":\"England\","
            "\"code\":\"GB\""
        "},"
        "\"seasons\":["
            "{\"year\":2024,\"current\":false},"
            "{\"year\":2025,\"current\":true}"
        "]"
    "}]"
    "}";

static int get_season_count(sqlite3 *connection)
{
    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        connection,
        "SELECT COUNT(*) FROM seasons WHERE competition_id = 1;",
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

static int get_current_season(sqlite3 *connection)
{
    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        connection,
        "SELECT name FROM seasons "
        "WHERE competition_id = 1 AND is_current = 1;",
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return -1;
    }

    int year = -1;

    if (sqlite3_step(statement) == SQLITE_ROW) {
        year = atoi(
            (const char *)sqlite3_column_text(statement, 0)
        );
    }

    sqlite3_finalize(statement);
    return year;
}

int main(void)
{
    Database database = {0};

    CHECK(
        database_open(&database, ":memory:") == SQLITE_OK,
        "Abre base de datos temporal"
    );

    sqlite3 *connection = database_get_connection(&database);

    CHECK(
        connection != NULL,
        "Conexión SQLite disponible"
    );

    const char *schema =
        "CREATE TABLE competitions ("
        "id INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL"
        ");"

        "CREATE TABLE seasons ("
        "id INTEGER PRIMARY KEY,"
        "competition_id INTEGER NOT NULL,"
        "name TEXT NOT NULL,"
        "is_current INTEGER NOT NULL DEFAULT 0,"
        "UNIQUE(competition_id, name)"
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

        "INSERT INTO competitions (id, name) "
        "VALUES (1, 'Premier League');";

    CHECK(
        database_execute(&database, schema) == SQLITE_OK,
        "Crea esquema de prueba"
    );

    ProviderMapping mapping = {0};

    snprintf(mapping.provider, sizeof(mapping.provider), "%s",
             "api-football");

    snprintf(mapping.entity_type, sizeof(mapping.entity_type), "%s",
             "competition");

    mapping.entity_id = 1;

    snprintf(mapping.external_id, sizeof(mapping.external_id), "%s",
             "39");

    CHECK(
        provider_mapping_repository_save(&database, &mapping) == SQLITE_OK,
        "Registra mapeo externo de Premier League"
    );

    CHECK(
        competition_sync_apply_league_json(
            &database,
            "api-football",
            1,
            valid_json
        ) == SQLITE_OK,
        "Sincroniza respuesta JSON válida"
    );

    CHECK(
        get_season_count(connection) == 2,
        "Guarda las dos temporadas"
    );

    CHECK(
        get_current_season(connection) == 2025,
        "Identifica correctamente la temporada actual"
    );

    CHECK(
        competition_sync_apply_league_json(
            &database,
            "api-football",
            1,
            valid_json
        ) == SQLITE_OK,
        "Repetir sincronización no genera errores"
    );

    CHECK(
        get_season_count(connection) == 2,
        "No duplica temporadas al sincronizar nuevamente"
    );

    const char *wrong_id_json =
        "{"
        "\"errors\":{},"
        "\"results\":1,"
        "\"response\":[{"
            "\"league\":{"
                "\"id\":140,"
                "\"name\":\"La Liga\","
                "\"type\":\"League\""
            "},"
            "\"country\":{\"name\":\"Spain\",\"code\":\"ES\"},"
            "\"seasons\":["
                "{\"year\":2025,\"current\":true}"
            "]"
        "}]"
        "}";

    CHECK(
        competition_sync_apply_league_json(
            &database,
            "api-football",
            1,
            wrong_id_json
        ) == SQLITE_MISMATCH,
        "Rechaza un identificador externo incorrecto"
    );

    CHECK(
        competition_sync_apply_league_json(
            &database,
            "api-football",
            1,
            "{json-invalido"
        ) == SQLITE_MISMATCH,
        "Rechaza JSON mal formado"
    );

    CHECK(
        get_season_count(connection) == 2,
        "Los errores no alteran las temporadas guardadas"
    );

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
