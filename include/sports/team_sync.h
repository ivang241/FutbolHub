
#ifndef FUTBOLHUB_TEAM_SYNC_H
#define FUTBOLHUB_TEAM_SYNC_H

#include <stddef.h>

#include "database/database.h"
#include "api/api_client.h"

typedef struct {
    size_t received;
    size_t created;
    size_t updated;
    size_t linked;
    size_t failed;
} TeamSyncStats;

int team_sync_apply_json(
    Database *database,
    const char *provider,
    int competition_id,
    int season_id,
    const char *json,
    TeamSyncStats *stats
);

int team_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id,
    int season_id,
    int season_year,
    TeamSyncStats *stats
);

#endif
