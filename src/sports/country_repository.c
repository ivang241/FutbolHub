#include "sports/country.h"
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



size_t country_repository_get_all(
    Database *database,
    Country *results,
    size_t capacity
)
{
    if (database == NULL || database_get_connection(database) == NULL) {
        return 0;
    }

    const char *sql =
        "SELECT code, name, flag, region "
        "FROM countries ORDER BY region, name;";

    sqlite3_stmt *statement = NULL;

    if (sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    ) != SQLITE_OK) {
        return 0;
    }

    size_t count = 0;
    int result;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            Country *country = &results[count];

            snprintf(country->code, sizeof(country->code), "%s",
                (const char *)sqlite3_column_text(statement, 0));

            snprintf(country->name, sizeof(country->name), "%s",
                (const char *)sqlite3_column_text(statement, 1));

            const unsigned char *flag = sqlite3_column_text(statement, 2);

            snprintf(country->flag, sizeof(country->flag), "%s",
                flag ? (const char *)flag : "");

            country->region = (CountryRegion)sqlite3_column_int(statement, 3);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}

int country_repository_get_by_code(
    Database *database,
    const char *code,
    Country *result
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        code == NULL ||
        result == NULL) {
        return SQLITE_MISUSE;
    }

    const char *sql =
        "SELECT code, name, flag, region "
        "FROM countries WHERE code = ?1 LIMIT 1;";

    sqlite3_stmt *statement = NULL;

    int status = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (status != SQLITE_OK) {
        return status;
    }

    sqlite3_bind_text(statement, 1, code, -1, SQLITE_TRANSIENT);

    status = sqlite3_step(statement);

    if (status == SQLITE_ROW) {
        snprintf(result->code, sizeof(result->code), "%s",
            (const char *)sqlite3_column_text(statement, 0));

        snprintf(result->name, sizeof(result->name), "%s",
            (const char *)sqlite3_column_text(statement, 1));

        const unsigned char *flag = sqlite3_column_text(statement, 2);

        snprintf(result->flag, sizeof(result->flag), "%s",
            flag ? (const char *)flag : "");

        result->region = (CountryRegion)sqlite3_column_int(statement, 3);

        status = SQLITE_OK;
    } else if (status == SQLITE_DONE) {
        status = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return status;
}

size_t country_repository_get_by_region(
    Database *database,
    CountryRegion region,
    Country *results,
    size_t capacity
)
{
    if (database == NULL || database_get_connection(database) == NULL) {
        return 0;
    }

    const char *sql =
        "SELECT code, name, flag, region "
        "FROM countries WHERE region = ?1 "
        "ORDER BY name;";

    sqlite3_stmt *statement = NULL;

    if (sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    ) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_int(statement, 1, region);

    size_t count = 0;
    int status;

    while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            Country *country = &results[count];

            snprintf(country->code, sizeof(country->code), "%s",
                (const char *)sqlite3_column_text(statement, 0));

            snprintf(country->name, sizeof(country->name), "%s",
                (const char *)sqlite3_column_text(statement, 1));

            const unsigned char *flag = sqlite3_column_text(statement, 2);

            snprintf(country->flag, sizeof(country->flag), "%s",
                flag ? (const char *)flag : "");

            country->region = (CountryRegion)sqlite3_column_int(statement, 3);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return status == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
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

    size_t count = COUNTRY_COUNT;
    const Country *seed_countries = countries;

    for (size_t i = 0; i < count; i++) {
        sqlite3_reset(statement);
        sqlite3_clear_bindings(statement);

        sqlite3_bind_text(
            statement, 1, seed_countries[i].code, -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_text(
            statement, 2, seed_countries[i].name, -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_text(
            statement, 3, seed_countries[i].flag, -1, SQLITE_TRANSIENT
        );

        sqlite3_bind_int(
            statement, 4, seed_countries[i].region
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