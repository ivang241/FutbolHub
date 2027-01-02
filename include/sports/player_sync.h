
#ifndef FUTBOLHUB_PLAYER_SYNC_H
#define FUTBOLHUB_PLAYER_SYNC_H

#include <stddef.h>

#include "database/database.h"
#include "api/api_client.h"

typedef struct {
    size_t received;
    size_t created;
    size_t updated;
    size_t linked;
    size_t failed;
} PlayerSyncStats;

/*
 * Procesa una respuesta JSON de /players/squads.
 * No realiza solicitudes HTTP.
 */
int player_sync_apply_json(
    Database *database,
    const char *provider,
    int team_id,
    int season_id,
    const char *json,
    PlayerSyncStats *stats
);

/*
 * Obtiene la plantilla de un equipo desde API-Football.
 */
int player_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int team_id,
    int season_id,
    PlayerSyncStats *stats
);

#endif
