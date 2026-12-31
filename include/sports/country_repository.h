
#ifndef FUTBOLHUB_COUNTRY_REPOSITORY_H
#define FUTBOLHUB_COUNTRY_REPOSITORY_H

#include <stddef.h>

#include "database/database.h"
#include "sports/country.h"

int country_repository_seed(Database *database);

size_t country_repository_get_all(
    Database *database,
    Country *results,
    size_t capacity
);

int country_repository_get_by_code(
    Database *database,
    const char *code,
    Country *result
);

size_t country_repository_get_by_region(
    Database *database,
    CountryRegion region,
    Country *results,
    size_t capacity
);

#endif
