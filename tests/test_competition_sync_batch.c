
#include "database/database.h"
#include "database/provider_mapping_repository.h"
#include "sports/competition_sync.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int mock_calls = 0;

static const int competition_ids[] = {
    12, 15, 16,
    6, 10, 11,
    34, 37, 38,
    39, 42, 43,
    17, 20, 33,
    140, 141, 142, 143
};

static int mock_get(
    void *user_data,
    const char *endpoint,
    ApiResponse *response
)
{
    (void)user_data;

    int external_id = 0;

    if (sscanf(endpoint, "/leagues?id=%d", &external_id) != 1) {
        return -1;
    }

    mock_calls++;

    /*
     * La segunda petición simula un ID externo incorrecto.
     */
    int returned_id = external_id;

    if (mock_calls == 2) {
        returned_id++;
    }

    char json[512];

    snprintf(
        json,
        sizeof(json),
        "{"
        "\"errors\":{},"
        "\"results\":1,"
        "\"response\":[{"
            "\"league\":{"
                "\"id\":%d,"
                "\"name\":\"Test League\","
                "\"type\":\"League\""
            "},"
            "\"country\":{\"name\":\"Test\",\"code\":\"TS\"},"
            "\"seasons\":["
                "{\"year\":2026,\"current\":true}"
            "]"
        "}]"
        "}",
        returned_id
    );

    response->body = malloc(strlen(json) + 1);

    if (response->body == NULL) {
        return -1;
    }

    strcpy(response->body, json);

    response->size = strlen(json);
    response->http_status = 200;
    response->transport_code = 0;

    return 0;
}

static int count_seasons(sqlite3 *connection)
{
    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        connection,
        "SELECT COUNT(*) FROM seasons;",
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
    int passed = 0;
    int failed = 0;

#define CHECK(condition, message) do { \
    if (condition) { \
        printf("[OK] %s\n", message); \
        passed++; \
    } else { \
        printf("[ERROR] %s\n", message); \
        failed++; \
    } \
} while (0)

    Database database = {0};

    CHECK(
        database_open(&database, ":memory:") == SQLITE_OK,
        "Abre SQLite temporal"
    );

    const char *schema =
        "CREATE TABLE countries ("
        "id INTEGER PRIMARY KEY,"
        "code TEXT NOT NULL UNIQUE"
        ");"

        "CREATE TABLE competitions ("
        "id INTEGER PRIMARY KEY,"
        "country_id INTEGER,"
        "name TEXT NOT NULL,"
        "type INTEGER NOT NULL,"
        "division INTEGER NOT NULL DEFAULT 0,"
        "status INTEGER NOT NULL DEFAULT 1,"
        "confederation TEXT"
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
        ");";

    CHECK(
        database_execute(&database, schema) == SQLITE_OK,
        "Crea esquema de prueba"
    );

    int mapping_errors = 0;

    for (size_t i = 0;
         i < sizeof(competition_ids) / sizeof(competition_ids[0]);
         i++) {

        char sql[256];

        snprintf(
            sql,
            sizeof(sql),
            "INSERT INTO competitions "
            "(id, name, type, division, status) "
            "VALUES (%d, 'Competition %d', 0, 1, 0);",
            competition_ids[i],
            competition_ids[i]
        );

        if (database_execute(&database, sql) != SQLITE_OK) {
            mapping_errors++;
            continue;
        }

        ProviderMapping mapping = {0};

        snprintf(
            mapping.provider,
            sizeof(mapping.provider),
            "%s",
            "api-football"
        );

        snprintf(
            mapping.entity_type,
            sizeof(mapping.entity_type),
            "%s",
            "competition"
        );

        mapping.entity_id = competition_ids[i];

        snprintf(
            mapping.external_id,
            sizeof(mapping.external_id),
            "%d",
            1000 + competition_ids[i]
        );

        if (provider_mapping_repository_save(
                &database,
                &mapping
            ) != SQLITE_OK) {
            mapping_errors++;
        }
    }

    CHECK(
        mapping_errors == 0,
        "Registra las 19 competiciones y sus mapeos"
    );

    ApiClient client = {0};

    client.initialized = 1;
    client.test_get = mock_get;

    CompetitionSyncStats stats = {0};

    int result = competition_sync_refresh_all(
        &database,
        &client,
        "api-football",
        2,
        &stats
    );

    CHECK(
        result == SQLITE_OK,
        "Ejecuta sincronización por lotes"
    );

    CHECK(
        stats.total == 19,
        "Detecta las 19 competiciones"
    );

    CHECK(
        stats.mapped == 19,
        "Detecta los 19 mapeos"
    );

    CHECK(
        stats.attempted == 2 && mock_calls == 2,
        "Respeta el límite de dos peticiones"
    );

    CHECK(
        stats.succeeded == 1,
        "Registra una sincronización correcta"
    );

    CHECK(
        stats.failed == 1,
        "Registra un fallo sin detener el lote"
    );

    CHECK(
        stats.skipped == 17,
        "Omite las 17 competiciones restantes"
    );

    CHECK(
        count_seasons(database_get_connection(&database)) == 1,
        "Solo guarda los datos de la respuesta válida"
    );

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
