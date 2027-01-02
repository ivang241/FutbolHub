
#ifndef FUTBOLHUB_MATCH_SYNC_H
#define FUTBOLHUB_MATCH_SYNC_H

#include <stddef.h>

#include "database/database.h"
#include "api/api_client.h"

typedef struct {
    size_t received;
    size_t created;
    size_t updated;
    size_t failed;
} MatchSyncStats;

int match_sync_apply_json(
    Database *database,
    const char *provider,
    const char *json,
    MatchSyncStats *stats
);

int match_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id,
    int season_year,
    MatchSyncStats *stats
);

#endif
