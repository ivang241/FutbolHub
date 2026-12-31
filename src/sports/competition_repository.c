
#include "sports/competition_repository.h"

#include <string.h>

static const Competition competitions[] = {

    /* MEXICO */

    {
        .id = 1,
        .country_code = "MX",
        .name = "Liga MX",
        .type = COMPETITION_LEAGUE,
        .division = 1,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 2,
        .country_code = "MX",
        .name = "Liga de Expansión MX",
        .type = COMPETITION_LEAGUE,
        .division = 2,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 3,
        .country_code = "MX",
        .name = "Liga Premier",
        .type = COMPETITION_LEAGUE,
        .division = 3,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 4,
        .country_code = "MX",
        .name = "Liga TDP",
        .type = COMPETITION_LEAGUE,
        .division = 4,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 5,
        .country_code = "MX",
        .name = "Copa MX",
        .type = COMPETITION_NATIONAL_CUP,
        .division = 0,
        .status = COMPETITION_HISTORICAL,
        .season = ""
    },

    /* ENGLAND */

    {
        .id = 6,
        .country_code = "GB",
        .name = "Premier League",
        .type = COMPETITION_LEAGUE,
        .division = 1,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 7,
        .country_code = "GB",
        .name = "Championship",
        .type = COMPETITION_LEAGUE,
        .division = 2,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 8,
        .country_code = "GB",
        .name = "League One",
        .type = COMPETITION_LEAGUE,
        .division = 3,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 9,
        .country_code = "GB",
        .name = "League Two",
        .type = COMPETITION_LEAGUE,
        .division = 4,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 10,
        .country_code = "GB",
        .name = "FA Cup",
        .type = COMPETITION_NATIONAL_CUP,
        .division = 0,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 11,
        .country_code = "GB",
        .name = "EFL Cup",
        .type = COMPETITION_LEAGUE_CUP,
        .division = 0,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    /* SPAIN */

    {
        .id = 12,
        .country_code = "ES",
        .name = "La Liga",
        .type = COMPETITION_LEAGUE,
        .division = 1,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 13,
        .country_code = "ES",
        .name = "Segunda División",
        .type = COMPETITION_LEAGUE,
        .division = 2,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 14,
        .country_code = "ES",
        .name = "Primera Federación",
        .type = COMPETITION_LEAGUE,
        .division = 3,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 15,
        .country_code = "ES",
        .name = "Copa del Rey",
        .type = COMPETITION_NATIONAL_CUP,
        .division = 0,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 16,
        .country_code = "ES",
        .name = "Supercopa de España",
        .type = COMPETITION_SUPER_CUP,
        .division = 0,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    /* GERMANY */

    {
        .id = 17,
        .country_code = "DE",
        .name = "Bundesliga",
        .type = COMPETITION_LEAGUE,
        .division = 1,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 18,
        .country_code = "DE",
        .name = "2. Bundesliga",
        .type = COMPETITION_LEAGUE,
        .division = 2,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 19,
        .country_code = "DE",
        .name = "3. Liga",
        .type = COMPETITION_LEAGUE,
        .division = 3,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    {
        .id = 20,
        .country_code = "DE",
        .name = "DFB-Pokal",
        .type = COMPETITION_NATIONAL_CUP,
        .division = 0,
        .status = COMPETITION_ACTIVE,
        .season = "2026-2027"
    },

    /* BRAZIL */

    {
        .id = 21,
        .country_code = "BR",
        .name = "Brasileirão Série A",
        .type = COMPETITION_LEAGUE,
        .division = 1,
        .status = COMPETITION_ACTIVE,
        .season = "2026"
    },

    {
        .id = 22,
        .country_code = "BR",
        .name = "Brasileirão Série B",
        .type = COMPETITION_LEAGUE,
        .division = 2,
        .status = COMPETITION_ACTIVE,
        .season = "2026"
    },

    {
        .id = 23,
        .country_code = "BR",
        .name = "Copa do Brasil",
        .type = COMPETITION_NATIONAL_CUP,
        .division = 0,
        .status = COMPETITION_ACTIVE,
        .season = "2026"
    },

    /* ARGENTINA */

    {
        .id = 24,
        .country_code = "AR",
        .name = "Primera División",
        .type = COMPETITION_LEAGUE,
        .division = 1,
        .status = COMPETITION_ACTIVE,
        .season = "2026"
    },

    {
        .id = 25,
        .country_code = "AR",
        .name = "Primera Nacional",
        .type = COMPETITION_LEAGUE,
        .division = 2,
        .status = COMPETITION_ACTIVE,
        .season = "2026"
    },

    {
        .id = 26,
        .country_code = "AR",
        .name = "Copa Argentina",
        .type = COMPETITION_NATIONAL_CUP,
        .division = 0,
        .status = COMPETITION_ACTIVE,
        .season = "2026"
    }

};

#define COMPETITION_COUNT \
    (sizeof(competitions) / sizeof(competitions[0]))

const Competition *competition_repository_get_all(
    size_t *count
)
{
    if (count != NULL) {
        *count = COMPETITION_COUNT;
    }

    return competitions;
}

const Competition *competition_repository_get_by_id(int id)
{
    for (size_t i = 0; i < COMPETITION_COUNT; i++) {

        if (competitions[i].id == id) {
            return &competitions[i];
        }
    }

    return NULL;
}

size_t competition_repository_get_by_country(
    const char *country_code,
    const Competition **results,
    size_t capacity
)
{
    size_t found = 0;

    if (country_code == NULL ||
        results == NULL ||
        capacity == 0) {
        return 0;
    }

    for (size_t i = 0; i < COMPETITION_COUNT; i++) {

        if (strcmp(
            competitions[i].country_code,
            country_code
        ) == 0) {

            if (found < capacity) {
                results[found] = &competitions[i];
            }

            found++;
        }
    }

    return found < capacity ? found : capacity;
}

size_t competition_repository_get_by_type(
    CompetitionType type,
    const Competition **results,
    size_t capacity
)
{
    size_t found = 0;

    if (results == NULL || capacity == 0) {
        return 0;
    }

    for (size_t i = 0; i < COMPETITION_COUNT; i++) {

        if (competitions[i].type == type) {

            if (found < capacity) {
                results[found] = &competitions[i];
            }

            found++;
        }
    }

    return found < capacity ? found : capacity;
}
