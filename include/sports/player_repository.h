#ifndef FUTBOLHUB_PLAYER_REPOSITORY_H
#define FUTBOLHUB_PLAYER_REPOSITORY_H

#include <stddef.h>

#include "database/database.h"
#include "sports/player.h"

int player_repository_create(
    Database *database,
    const Player *player,
    int *created_id
);

int player_repository_update(
    Database *database,
    const Player *player
);

int player_repository_get_by_id(
    Database *database,
    int id,
    Player *result
);

size_t player_repository_get_all(
    Database *database,
    Player *results,
    size_t capacity
);

size_t player_repository_get_by_team(
    Database *database,
    int team_id,
    int season_id,
    Player *results,
    size_t capacity
);

size_t player_repository_search(
    Database *database,
    const char *query,
    Player *results,
    size_t capacity
);

#endif