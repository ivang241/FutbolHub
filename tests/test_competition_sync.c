#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sqlite3.h>

#include "database/database.h"
#include "sports/competition_sync.h"

int main(void)
{
    printf("========================================\n");
    printf(" FUTBOLHUB - COMPETITION SYNC TEST\n");
    printf("========================================\n\n");

    const char *local_app_data = getenv("LOCALAPPDATA");

    if (local_app_data == NULL) {
        fprintf(stderr, "ERROR: LOCALAPPDATA no está definido.\n");
        return 1;
    }

    char database_path[1024];

    snprintf(
        database_path,
        sizeof(database_path),
        "%s/FutbolHub/futbolhub.db",
        local_app_data
    );

    Database database = {0};

    int result = database_open(&database, database_path);

    if (result != SQLITE_OK) {
        fprintf(stderr, "ERROR: No se pudo abrir SQLite.\n");
        return 1;
    }

    CompetitionSyncItem items[COMPETITION_SYNC_TARGET_COUNT] = {0};
    size_t count = 0;

    printf("[TEST 1] Consultando estado de competiciones...\n");

    result = competition_sync_get_overview(
        &database,
        "api-football",
        items,
        COMPETITION_SYNC_TARGET_COUNT,
        &count
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "ERROR: No se pudo obtener el estado. Código: %d\n",
            result
        );

        database_close(&database);
        return 1;
    }

    printf("OK: Consulta completada.\n\n");

    printf("[TEST 2] Resultados:\n\n");

    printf(
        "%-5s %-30s %-15s %-15s\n",
        "ID",
        "COMPETICION",
        "ESTADO",
        "ID EXTERNO"
    );

    printf(
        "-----------------------------------------------------------------------\n"
    );

    size_t mapped_count = 0;
    size_t pending_count = 0;
    int premier_league_verified = 0;

    for (size_t i = 0; i < count; i++) {
        CompetitionSyncItem *item = &items[i];

        const char *status = item->is_mapped
            ? "VINCULADA"
            : "PENDIENTE";

        const char *external_id = item->is_mapped
            ? item->external_id
            : "-";

        printf(
            "%-5d %-30s %-15s %-15s\n",
            item->competition_id,
            item->competition_name,
            status,
            external_id
        );

        if (item->is_mapped) {
            mapped_count++;
        } else {
            pending_count++;
        }

        if (item->competition_id == 6 &&
            item->is_mapped &&
            strcmp(item->external_id, "39") == 0) {
            premier_league_verified = 1;
        }
    }

    printf(
        "\nTotal: %zu | Vinculadas: %zu | Pendientes: %zu\n",
        count,
        mapped_count,
        pending_count
    );

    printf("\n[TEST 3] Validaciones:\n");

    int tests_passed = 0;
    int tests_failed = 0;

    if (count == COMPETITION_SYNC_TARGET_COUNT) {
        printf("[OK] Se encontraron las 19 competiciones.\n");
        tests_passed++;
    } else {
        printf("[ERROR] Cantidad incorrecta de competiciones.\n");
        tests_failed++;
    }

    if (mapped_count == 1 && pending_count == 18) {
        printf("[OK] Estado de vinculacion: 1 vinculada y 18 pendientes.\n");
        tests_passed++;
    } else {
        printf("[ERROR] El estado de vinculacion no coincide.\n");
        tests_failed++;
    }

    if (premier_league_verified) {
        printf("[OK] Premier League: ID interno 6 -> ID externo 39.\n");
        tests_passed++;
    } else {
        printf("[ERROR] No se verifico el mapeo de Premier League.\n");
        tests_failed++;
    }

    printf("\n========================================\n");
    printf(" PRUEBAS CORRECTAS: %d\n", tests_passed);
    printf(" PRUEBAS FALLIDAS:  %d\n", tests_failed);
    printf("========================================\n");

    database_close(&database);

    return tests_failed == 0 ? 0 : 1;
}