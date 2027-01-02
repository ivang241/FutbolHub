
#ifndef FUTBOLHUB_STANDING_SYNC_H
#define FUTBOLHUB_STANDING_SYNC_H

#include "database/database.h"
#include "api/api_client.h"

#include <stddef.h>

typedef struct {
    size_t received;
    size_t saved;
    size_t failed;
} StandingSyncStats;

int standing_sync_apply_json(
    Database *database,
    const char *provider,
    int competition_id,
    int season_id,
    const char *json,
    StandingSyncStats *stats
);

int standing_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id,
    int season_id,
    int season_year,
    StandingSyncStats *stats
);

#endif
