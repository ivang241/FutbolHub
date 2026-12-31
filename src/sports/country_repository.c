
#include "sports/country_repository.h"
#include "database/database.h"
#include <string.h>
#include <stdio.h>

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

int country_repository_seed(Database *database)
{
    if (database == NULL ||
        database_get_connection(database) == NULL) {
        return SQLITE_MISUSE;
    }

    const char *sql =
        "INSERT OR IGNORE INTO countries "
        "(code, name, flag, region) "
        "VALUES (?1, ?2, ?3, ?4);";

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[Países] Error preparando inserción: %s\n",
            sqlite3_errmsg(database_get_connection(database))
        );
        return result;
    }

    size_t count = 0;
    const Country *countries = country_repository_get_all(&count);

    for (size_t i = 0; i < count; i++) {
        sqlite3_reset(statement);
        sqlite3_clear_bindings(statement);

        sqlite3_bind_text(
            statement, 1, countries[i].code, -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_text(
            statement, 2, countries[i].name, -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_text(
            statement, 3, countries[i].flag, -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_int(
            statement, 4, countries[i].region
        );

        result = sqlite3_step(statement);

        if (result != SQLITE_DONE) {
            fprintf(
                stderr,
                "[Países] Error insertando %s: %s\n",
                countries[i].name,
                sqlite3_errmsg(database_get_connection(database))
            );

            sqlite3_finalize(statement);
            return result;
        }
    }

    sqlite3_finalize(statement);

    printf(
        "[Países] %zu países sincronizados con SQLite.\n",
        count
    );

    return SQLITE_OK;
}