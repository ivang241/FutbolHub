#ifndef FUTBOLHUB_COUNTRY_REPOSITORY_H
#define FUTBOLHUB_COUNTRY_REPOSITORY_H

#include <stddef.h>

#include "sports/country.h"
#include "database/database.h"

const Country *country_repository_get_all(size_t *count);

const Country *country_repository_get_by_code(
    const char *code
);

size_t country_repository_get_by_region(
    CountryRegion region,
    const Country **results,
    size_t capacity
);

int country_repository_seed(Database *database);

#endif