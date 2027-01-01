#ifndef FUTBOLHUB_COMPETITION_SYNC_H
#define FUTBOLHUB_COMPETITION_SYNC_H

#include <stddef.h>

#include "database/database.h"
#include "api/api_client.h"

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


/*
 * Aplica una respuesta JSON de API-Football a una competición
 * interna previamente vinculada.
 *
 * provider: nombre del proveedor, por ejemplo "api-football".
 * competition_id: ID interno de FutbolHub.
 * json: respuesta completa del endpoint /leagues?id=...
 *
 * Devuelve SQLITE_OK si se sincronizan las temporadas.
 */
int competition_sync_apply_league_json(
    Database *database,
    const char *provider,
    int competition_id,
    const char *json
);

/*
 * Consulta API-Football y sincroniza una competición vinculada.
 * Realiza una petición HTTP.
 */
int competition_sync_refresh_one(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id
);

typedef struct {
    size_t total;
    size_t mapped;
    size_t attempted;
    size_t succeeded;
    size_t failed;
    size_t skipped;
} CompetitionSyncStats;

int competition_sync_refresh_all(
    Database *database,
    ApiClient *client,
    const char *provider,
    size_t max_requests,
    CompetitionSyncStats *stats
);

#endif