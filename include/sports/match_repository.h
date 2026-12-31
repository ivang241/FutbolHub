
#ifndef FUTBOLHUB_MATCH_REPOSITORY_H
#define FUTBOLHUB_MATCH_REPOSITORY_H

#include <stddef.h>
#include "sports/match.h"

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
