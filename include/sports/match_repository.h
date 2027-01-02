
#ifndef FUTBOLHUB_MATCH_REPOSITORY_H
#define FUTBOLHUB_MATCH_REPOSITORY_H

#include <stddef.h>

#include "database/database.h"
#include "sports/match.h"

/* Funciones del repositorio SQLite */

int match_repository_create(
    Database *database,
    const Match *match,
    int *created_id
);

int match_repository_update(
    Database *database,
    const Match *match
);

int match_repository_get_by_id_db(
    Database *database,
    int id,
    Match *result
);

size_t match_repository_get_all_db(
    Database *database,
    Match *results,
    size_t capacity
);

size_t match_repository_get_by_competition(
    Database *database,
    int competition_id,
    int season_id,
    Match *results,
    size_t capacity
);

size_t match_repository_get_by_date_db(
    Database *database,
    const char *date,
    Match *results,
    size_t capacity
);

size_t match_repository_get_by_status_db(
    Database *database,
    MatchStatus status,
    Match *results,
    size_t capacity
);

size_t match_repository_search_db(
    Database *database,
    const char *query,
    Match *results,
    size_t capacity
);

int match_repository_delete(
    Database *database,
    int id
);

/* Compatibilidad temporal con el repositorio anterior de demostración */

const Match *match_repository_get_all(size_t *count);

const Match *match_repository_get_by_id(int id);

size_t match_repository_get_by_status(
    MatchStatus status,
    const Match **results,
    size_t capacity
);

size_t match_repository_search(
    const char *query,
    const Match **results,
    size_t capacity
);

size_t match_repository_get_by_date(
    const char *date,
    const Match **results,
    size_t capacity
);

#endif
