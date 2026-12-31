
#include "sports/country_repository.h"

#include <string.h>

static const Country countries[] = {

    /* North America */

    {
        .code = "MX",
        .name = "México",
        .flag = "🇲🇽",
        .region = REGION_NORTH_AMERICA
    },

    {
        .code = "US",
        .name = "Estados Unidos",
        .flag = "🇺🇸",
        .region = REGION_NORTH_AMERICA
    },

    {
        .code = "CA",
        .name = "Canadá",
        .flag = "🇨🇦",
        .region = REGION_NORTH_AMERICA
    },

    /* South America */

    {
        .code = "AR",
        .name = "Argentina",
        .flag = "🇦🇷",
        .region = REGION_SOUTH_AMERICA
    },

    {
        .code = "BR",
        .name = "Brasil",
        .flag = "🇧🇷",
        .region = REGION_SOUTH_AMERICA
    },

    {
        .code = "CO",
        .name = "Colombia",
        .flag = "🇨🇴",
        .region = REGION_SOUTH_AMERICA
    },

    {
        .code = "CL",
        .name = "Chile",
        .flag = "🇨🇱",
        .region = REGION_SOUTH_AMERICA
    },

    {
        .code = "UY",
        .name = "Uruguay",
        .flag = "🇺🇾",
        .region = REGION_SOUTH_AMERICA
    },

    /* Europe */

    {
        .code = "ES",
        .name = "España",
        .flag = "🇪🇸",
        .region = REGION_EUROPE
    },

    {
        .code = "GB",
        .name = "Inglaterra",
        .flag = "🇬🇧",
        .region = REGION_EUROPE
    },

    {
        .code = "DE",
        .name = "Alemania",
        .flag = "🇩🇪",
        .region = REGION_EUROPE
    },

    {
        .code = "IT",
        .name = "Italia",
        .flag = "🇮🇹",
        .region = REGION_EUROPE
    },

    {
        .code = "FR",
        .name = "Francia",
        .flag = "🇫🇷",
        .region = REGION_EUROPE
    },

    {
        .code = "PT",
        .name = "Portugal",
        .flag = "🇵🇹",
        .region = REGION_EUROPE
    },

    {
        .code = "NL",
        .name = "Países Bajos",
        .flag = "🇳🇱",
        .region = REGION_EUROPE
    },

    /* Asia */

    {
        .code = "JP",
        .name = "Japón",
        .flag = "🇯🇵",
        .region = REGION_ASIA
    },

    {
        .code = "KR",
        .name = "Corea del Sur",
        .flag = "🇰🇷",
        .region = REGION_ASIA
    },

    {
        .code = "SA",
        .name = "Arabia Saudita",
        .flag = "🇸🇦",
        .region = REGION_ASIA
    },

    /* Africa */

    {
        .code = "MA",
        .name = "Marruecos",
        .flag = "🇲🇦",
        .region = REGION_AFRICA
    },

    {
        .code = "EG",
        .name = "Egipto",
        .flag = "🇪🇬",
        .region = REGION_AFRICA
    },

    {
        .code = "ZA",
        .name = "Sudáfrica",
        .flag = "🇿🇦",
        .region = REGION_AFRICA
    },

    /* Oceania */

    {
        .code = "AU",
        .name = "Australia",
        .flag = "🇦🇺",
        .region = REGION_OCEANIA
    },

    {
        .code = "NZ",
        .name = "Nueva Zelanda",
        .flag = "🇳🇿",
        .region = REGION_OCEANIA
    }

};

#define COUNTRY_COUNT \
    (sizeof(countries) / sizeof(countries[0]))

const Country *country_repository_get_all(size_t *count)
{
    if (count != NULL) {
        *count = COUNTRY_COUNT;
    }

    return countries;
}

const Country *country_repository_get_by_code(
    const char *code
)
{
    if (code == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < COUNTRY_COUNT; i++) {

        if (strcmp(countries[i].code, code) == 0) {
            return &countries[i];
        }
    }

    return NULL;
}

size_t country_repository_get_by_region(
    CountryRegion region,
    const Country **results,
    size_t capacity
)
{
    size_t found = 0;

    if (results == NULL || capacity == 0) {
        return 0;
    }

    for (size_t i = 0; i < COUNTRY_COUNT; i++) {

        if (countries[i].region == region) {

            if (found < capacity) {
                results[found] = &countries[i];
            }

            found++;
        }
    }

    return found < capacity ? found : capacity;
}
