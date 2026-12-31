
#ifndef FUTBOLHUB_COMPETITION_REPOSITORY_H
#define FUTBOLHUB_COMPETITION_REPOSITORY_H

#include <stddef.h>

#include "database/database.h"
#include "sports/competition.h"

/* Inserta las competiciones iniciales si todavía no existen. */
int competition_repository_seed(Database *database);

/* Consultas desde SQLite. */
size_t competition_repository_get_all(
    Database *database,
    Competition *results,
    size_t capacity
);

int competition_repository_get_by_id(
    Database *database,
    int id,
    Competition *result
);

size_t competition_repository_get_by_country(
    Database *database,
    const char *country_code,
    Competition *results,
    size_t capacity
);

size_t competition_repository_get_by_type(
    Database *database,
    CompetitionType type,
    Competition *results,
    size_t capacity
);

int competition_repository_create(
    Database *database,
    const Competition *competition,
    int *created_id
);

int competition_repository_add_season(
    Database *database,
    int competition_id,
    const char *season_name,
    int is_current
);

size_t competition_repository_get_international(
    Database *database,
    Competition *results,
    size_t capacity
);

size_t competition_repository_get_by_confederation(
    Database *database,
    const char *confederation,
    Competition *results,
    size_t capacity
);

#endif
