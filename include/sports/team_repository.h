#ifndef FUTBOLHUB_TEAM_REPOSITORY_H
#define FUTBOLHUB_TEAM_REPOSITORY_H

#include <stddef.h>

#include "database/database.h"
#include "sports/team.h"

int team_repository_create(
    Database *database,
    const Team *team,
    int *created_id
);

int team_repository_update(
    Database *database,
    const Team *team
);

int team_repository_get_by_id(
    Database *database,
    int id,
    Team *result
);

size_t team_repository_get_all(
    Database *database,
    Team *results,
    size_t capacity
);

size_t team_repository_get_by_country(
    Database *database,
    const char *country_code,
    Team *results,
    size_t capacity
);

size_t team_repository_search(
    Database *database,
    const char *query,
    Team *results,
    size_t capacity
);

#endif