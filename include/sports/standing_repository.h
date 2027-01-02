
#ifndef FUTBOLHUB_STANDING_REPOSITORY_H
#define FUTBOLHUB_STANDING_REPOSITORY_H

#include <stddef.h>

#include "database/database.h"
#include "sports/standing.h"

int standing_repository_save(
    Database *database,
    const Standing *standing
);

int standing_repository_get_by_team(
    Database *database,
    int season_id,
    int team_id,
    Standing *result
);

size_t standing_repository_get_by_season(
    Database *database,
    int season_id,
    Standing *results,
    size_t capacity
);

int standing_repository_delete_by_season(
    Database *database,
    int season_id
);

#endif
