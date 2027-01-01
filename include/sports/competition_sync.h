#ifndef FUTBOLHUB_COMPETITION_SYNC_H
#define FUTBOLHUB_COMPETITION_SYNC_H

#include <stddef.h>

#include "database/database.h"

#define COMPETITION_SYNC_TARGET_COUNT 19

typedef struct {
    int competition_id;
    char competition_name[100];
    int is_mapped;
    char external_id[128];
} CompetitionSyncItem;

/*
 * Obtiene el estado de vinculación de las 19 competiciones
 * seleccionadas para un proveedor.
 *
 * is_mapped:
 *   1 = tiene identificador externo.
 *   0 = pendiente de vinculación.
 *
 * Devuelve SQLITE_OK si la consulta se completa correctamente.
 */
int competition_sync_get_overview(
    Database *database,
    const char *provider,
    CompetitionSyncItem *items,
    size_t capacity,
    size_t *result_count
);

#endif