
#include "database/database.h"
#include "sports/competition_sync.h"

#include <stdio.h>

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

int main(void)
{
    Database database = {0};

    CHECK(
        database_open(&database, ":memory:") == SQLITE_OK,
        "Abre SQLite temporal"
    );

    CHECK(
        database_execute(
            &database,
            "CREATE TABLE provider_mappings ("
            "id INTEGER PRIMARY KEY,"
            "provider TEXT NOT NULL,"
            "entity_type TEXT NOT NULL,"
            "entity_id INTEGER NOT NULL,"
            "external_id TEXT NOT NULL,"
            "UNIQUE(provider, entity_type, external_id),"
            "UNIQUE(provider, entity_type, entity_id)"
            ");"
        ) == SQLITE_OK,
        "Crea tabla de mapeos"
    );

    ApiClient client = {0};

    CHECK(
        competition_sync_refresh_one(
            &database,
            &client,
            "api-football",
            1
        ) == SQLITE_MISUSE,
        "Rechaza cliente HTTP sin inicializar"
    );

    client.initialized = 1;
    client.handle = (void *)1;

    CHECK(
        competition_sync_refresh_one(
            &database,
            &client,
            "api-football",
            1
        ) == SQLITE_NOTFOUND,
        "Rechaza competición sin mapeo externo"
    );

    CHECK(
        competition_sync_refresh_one(
            &database,
            &client,
            "api-football",
            0
        ) == SQLITE_MISUSE,
        "Rechaza identificador interno inválido"
    );

    database_close(&database);

    printf(
        "\nResultado: %d correctas, %d fallidas.\n",
        passed,
        failed
    );

    return failed == 0 ? 0 : 1;
}
