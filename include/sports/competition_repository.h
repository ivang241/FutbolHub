
#ifndef FUTBOLHUB_COMPETITION_REPOSITORY_H
#define FUTBOLHUB_COMPETITION_REPOSITORY_H

#include <stddef.h>

#include "sports/competition.h"

const Competition *competition_repository_get_all(
    size_t *count
);

const Competition *competition_repository_get_by_id(
    int id
);

size_t competition_repository_get_by_country(
    const char *country_code,
    const Competition **results,
    size_t capacity
);

size_t competition_repository_get_by_type(
    CompetitionType type,
    const Competition **results,
    size_t capacity
);

#endif
