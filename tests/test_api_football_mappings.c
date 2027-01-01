#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sqlite3.h>

#include "database/database.h"

typedef struct {
    int internal_id;
    const char *external_id;
    const char *name;
} ExpectedMapping;

static const ExpectedMapping expected[] = {
    {6,   "39",  "Premier League"},
    {12,  "140", "La Liga"},
    {15,  "143", "Copa del Rey"},
    {16,  "556", "Supercopa de España"},
    {10,  "45",  "FA Cup"},
    {11,  "48",  "EFL Cup"},
    {34,  "135", "Serie A"},
    {37,  "137", "Coppa Italia"},
    {38,  "547", "Supercoppa Italiana"},
    {39,  "61",  "Ligue 1"},
    {42,  "66",  "Coupe de France"},
    {43,  "526", "Trophée des Champions"},
    {17,  "78",  "Bundesliga"},
    {20,  "81",  "DFB-Pokal"},
    {33,  "529", "DFL-Supercup"},
    {140, "2",   "UEFA Champions League"},
    {141, "3",   "UEFA Europa League"},
    {142, "848", "UEFA Conference League"},
    {143, "531", "UEFA Super Cup"}
};

#define EXPECTED_COUNT \
    (sizeof(expected) / sizeof(expected[0]))

int main(void)
{
    const char *local_app_data = getenv("LOCALAPPDATA");

    if (local_app_data == NULL) {
        fprintf(stderr, "ERROR: LOCALAPPDATA no está definido.\n");
        return 1;
    }

    char path[1024];

    snprintf(
        path,
        sizeof(path),
        "%s/FutbolHub/futbolhub.db",
        local_app_data
    );

    Database database = {0};

    if (database_open(&database, path) != SQLITE_OK) {
        fprintf(stderr, "ERROR: No se pudo abrir la base de datos.\n");
        return 1;
    }

    sqlite3 *connection = database_get_connection(&database);
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT external_id "
        "FROM provider_mappings "
        "WHERE provider = 'api-football' "
        "AND entity_type = 'competition' "
        "AND entity_id = ?1;";

    int result = sqlite3_prepare_v2(
        connection,
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        fprintf(stderr, "ERROR SQL: %s\n", sqlite3_errmsg(connection));
        database_close(&database);
        return 1;
    }

    int passed = 0;
    int failed = 0;

    printf("\n=== FUTBOLHUB API-FOOTBALL MAPPINGS ===\n\n");

    for (size_t i = 0; i < EXPECTED_COUNT; i++) {
        sqlite3_reset(statement);
        sqlite3_clear_bindings(statement);

        sqlite3_bind_int(statement, 1, expected[i].internal_id);

        result = sqlite3_step(statement);

        if (result == SQLITE_ROW) {
            const unsigned char *value = sqlite3_column_text(statement, 0);

            if (value != NULL &&
                strcmp((const char *)value, expected[i].external_id) == 0) {
                printf(
                    "[OK] %-25s %d -> %s\n",
                    expected[i].name,
                    expected[i].internal_id,
                    expected[i].external_id
                );
                passed++;
            } else {
                printf(
                    "[ERROR] %s: esperado %s, encontrado %s\n",
                    expected[i].name,
                    expected[i].external_id,
                    value != NULL ? (const char *)value : "NULL"
                );
                failed++;
            }
        } else {
            printf(
                "[ERROR] %s: mapeo no encontrado.\n",
                expected[i].name
            );
            failed++;
        }
    }

    sqlite3_finalize(statement);

    printf("\n========================================\n");
    printf("Mapeos correctos: %d/%zu\n", passed, EXPECTED_COUNT);
    printf("Mapeos fallidos:  %d\n", failed);
    printf("========================================\n");

    database_close(&database);

    return failed == 0 ? 0 : 1;
}