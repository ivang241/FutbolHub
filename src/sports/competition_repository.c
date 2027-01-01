
#include "sports/competition_repository.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *country_code;
    const char *name;
    CompetitionType type;
    int division;
    CompetitionStatus status;
    const char *season;
} CompetitionSeed;

static const CompetitionSeed initial_competitions[] = {
    {"MX", "Liga MX", COMPETITION_LEAGUE, 1, COMPETITION_ACTIVE, "2026-2027"},
    {"MX", "Liga de Expansión MX", COMPETITION_LEAGUE, 2, COMPETITION_ACTIVE, "2026-2027"},
    {"MX", "Liga Premier", COMPETITION_LEAGUE, 3, COMPETITION_ACTIVE, "2026-2027"},
    {"MX", "Liga TDP", COMPETITION_LEAGUE, 4, COMPETITION_ACTIVE, "2026-2027"},
    {"MX", "Copa MX", COMPETITION_NATIONAL_CUP, 0, COMPETITION_HISTORICAL, ""},

    {"GB", "Premier League", COMPETITION_LEAGUE, 1, COMPETITION_ACTIVE, "2026-2027"},
    {"GB", "Championship", COMPETITION_LEAGUE, 2, COMPETITION_ACTIVE, "2026-2027"},
    {"GB", "League One", COMPETITION_LEAGUE, 3, COMPETITION_ACTIVE, "2026-2027"},
    {"GB", "League Two", COMPETITION_LEAGUE, 4, COMPETITION_ACTIVE, "2026-2027"},
    {"GB", "FA Cup", COMPETITION_NATIONAL_CUP, 0, COMPETITION_ACTIVE, "2026-2027"},
    {"GB", "EFL Cup", COMPETITION_LEAGUE_CUP, 0, COMPETITION_ACTIVE, "2026-2027"},

    {"ES", "La Liga", COMPETITION_LEAGUE, 1, COMPETITION_ACTIVE, "2026-2027"},
    {"ES", "Segunda División", COMPETITION_LEAGUE, 2, COMPETITION_ACTIVE, "2026-2027"},
    {"ES", "Primera Federación", COMPETITION_LEAGUE, 3, COMPETITION_ACTIVE, "2026-2027"},
    {"ES", "Copa del Rey", COMPETITION_NATIONAL_CUP, 0, COMPETITION_ACTIVE, "2026-2027"},
    {"ES", "Supercopa de España", COMPETITION_SUPER_CUP, 0, COMPETITION_ACTIVE, "2026-2027"},

    {"DE", "Bundesliga", COMPETITION_LEAGUE, 1, COMPETITION_ACTIVE, "2026-2027"},
    {"DE", "2. Bundesliga", COMPETITION_LEAGUE, 2, COMPETITION_ACTIVE, "2026-2027"},
    {"DE", "3. Liga", COMPETITION_LEAGUE, 3, COMPETITION_ACTIVE, "2026-2027"},
    {"DE", "DFB-Pokal", COMPETITION_NATIONAL_CUP, 0, COMPETITION_ACTIVE, "2026-2027"},

    {"BR", "Brasileirão Série A", COMPETITION_LEAGUE, 1, COMPETITION_ACTIVE, "2026"},
    {"BR", "Brasileirão Série B", COMPETITION_LEAGUE, 2, COMPETITION_ACTIVE, "2026"},
    {"BR", "Copa do Brasil", COMPETITION_NATIONAL_CUP, 0, COMPETITION_ACTIVE, "2026"},

    {"AR", "Primera División", COMPETITION_LEAGUE, 1, COMPETITION_ACTIVE, "2026"},
    {"AR", "Primera Nacional", COMPETITION_LEAGUE, 2, COMPETITION_ACTIVE, "2026"},
    {"AR", "Copa Argentina", COMPETITION_NATIONAL_CUP, 0, COMPETITION_ACTIVE, "2026"}
};

#define INITIAL_COMPETITION_COUNT \
    (sizeof(initial_competitions) / sizeof(initial_competitions[0]))

static void copy_text(
    char *destination,
    size_t capacity,
    const unsigned char *source
)
{
    if (capacity == 0) {
        return;
    }

    snprintf(
        destination,
        capacity,
        "%s",
        source != NULL ? (const char *)source : ""
    );
}

static void read_competition(
    sqlite3_stmt *statement,
    Competition *competition
)
{
    competition->id = sqlite3_column_int(statement, 0);

    copy_text(
        competition->country_code,
        sizeof(competition->country_code),
        sqlite3_column_text(statement, 1)
    );

    copy_text(
        competition->name,
        sizeof(competition->name),
        sqlite3_column_text(statement, 2)
    );

    competition->type =
        (CompetitionType)sqlite3_column_int(statement, 3);

    competition->division = sqlite3_column_int(statement, 4);

    competition->status =
        (CompetitionStatus)sqlite3_column_int(statement, 5);

    copy_text(
        competition->season,
        sizeof(competition->season),
        sqlite3_column_text(statement, 6)
    );

    copy_text(
        competition->confederation,
        sizeof(competition->confederation),
        sqlite3_column_text(statement, 7)
    );
}

static const char *competition_select_sql =
    "SELECT c.id, COALESCE(co.code, ''), c.name, c.type, c.division, c.status, "
    "COALESCE(s.name, ''), COALESCE(c.confederation, '') "
    "FROM competitions c "
    "LEFT JOIN countries co ON co.id = c.country_id "
    "LEFT JOIN seasons s ON s.competition_id = c.id "
    "AND s.is_current = 1 ";

int competition_repository_seed(Database *database)
{
    if (database == NULL ||
        database_get_connection(database) == NULL) {
        return SQLITE_MISUSE;
    }

    sqlite3 *connection = database_get_connection(database);
    sqlite3_stmt *competition_statement = NULL;
    sqlite3_stmt *season_statement = NULL;

    const char *competition_sql =
        "INSERT INTO competitions "
        "(country_id, name, type, division, status) "
        "SELECT id, ?1, ?2, ?3, ?4 FROM countries "
        "WHERE code = ?5 "
        "AND NOT EXISTS ("
        "SELECT 1 FROM competitions "
        "WHERE country_id = countries.id AND name = ?1"
        ");";

    const char *season_sql =
        "INSERT INTO seasons "
        "(competition_id, name, is_current) "
        "SELECT id, ?1, 1 FROM competitions "
        "WHERE country_id = (SELECT id FROM countries WHERE code = ?2) "
        "AND name = ?3 "
        "AND NOT EXISTS ("
        "SELECT 1 FROM seasons "
        "WHERE competition_id = competitions.id AND name = ?1"
        ");";

    int result = sqlite3_prepare_v2(
        connection,
        competition_sql,
        -1,
        &competition_statement,
        NULL
    );

    if (result != SQLITE_OK) {
        fprintf(stderr, "[Competiciones] %s\n", sqlite3_errmsg(connection));
        return result;
    }

    result = sqlite3_prepare_v2(
        connection,
        season_sql,
        -1,
        &season_statement,
        NULL
    );

    if (result != SQLITE_OK) {
        fprintf(stderr, "[Temporadas] %s\n", sqlite3_errmsg(connection));
        sqlite3_finalize(competition_statement);
        return result;
    }

    for (size_t i = 0; i < INITIAL_COMPETITION_COUNT; i++) {
        const CompetitionSeed *seed = &initial_competitions[i];

        sqlite3_reset(competition_statement);
        sqlite3_clear_bindings(competition_statement);

        sqlite3_bind_text(competition_statement, 1, seed->name, -1, SQLITE_STATIC);
        sqlite3_bind_int(competition_statement, 2, seed->type);
        sqlite3_bind_int(competition_statement, 3, seed->division);
        sqlite3_bind_int(competition_statement, 4, seed->status);
        sqlite3_bind_text(competition_statement, 5, seed->country_code, -1, SQLITE_STATIC);

        result = sqlite3_step(competition_statement);

        if (result != SQLITE_DONE) {
            fprintf(stderr, "[Competiciones] Error con %s: %s\n",
                seed->name, sqlite3_errmsg(connection));
            sqlite3_finalize(competition_statement);
            sqlite3_finalize(season_statement);
            return result;
        }

        if (seed->season[0] != '\0') {
            sqlite3_reset(season_statement);
            sqlite3_clear_bindings(season_statement);

            sqlite3_bind_text(season_statement, 1, seed->season, -1, SQLITE_STATIC);
            sqlite3_bind_text(season_statement, 2, seed->country_code, -1, SQLITE_STATIC);
            sqlite3_bind_text(season_statement, 3, seed->name, -1, SQLITE_STATIC);

            result = sqlite3_step(season_statement);

            if (result != SQLITE_DONE) {
                fprintf(stderr, "[Temporadas] Error con %s: %s\n",
                    seed->name, sqlite3_errmsg(connection));
                sqlite3_finalize(competition_statement);
                sqlite3_finalize(season_statement);
                return result;
            }
        }
    }

    sqlite3_finalize(competition_statement);
    sqlite3_finalize(season_statement);

    printf(
        "[Competiciones] %zu registros iniciales verificados en SQLite.\n",
        INITIAL_COMPETITION_COUNT
    );

    return SQLITE_OK;
}

size_t competition_repository_get_all(
    Database *database,
    Competition *results,
    size_t capacity
)
{
    if (database == NULL || database_get_connection(database) == NULL) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s ORDER BY co.name, c.name;",
        competition_select_sql
    );

    sqlite3_stmt *statement = NULL;
    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    sqlite3_free(sql);

    if (result != SQLITE_OK) {
        return 0;
    }

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_competition(statement, &results[count]);
        }
        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}

int competition_repository_get_by_id(
    Database *database,
    int id,
    Competition *result_competition
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        result_competition == NULL) {
        return SQLITE_MISUSE;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE c.id = ?1 LIMIT 1;",
        competition_select_sql
    );

    sqlite3_stmt *statement = NULL;
    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    sqlite3_free(sql);

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(statement, 1, id);
    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        read_competition(statement, result_competition);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);
    return result;
}

size_t competition_repository_get_by_country(
    Database *database,
    const char *country_code,
    Competition *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        country_code == NULL) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE co.code = ?1 ORDER BY c.division, c.name;",
        competition_select_sql
    );

    sqlite3_stmt *statement = NULL;
    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    sqlite3_free(sql);

    if (result != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_text(statement, 1, country_code, -1, SQLITE_TRANSIENT);

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_competition(statement, &results[count]);
        }
        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}

size_t competition_repository_get_by_type(
    Database *database,
    CompetitionType type,
    Competition *results,
    size_t capacity
)
{
    if (database == NULL || database_get_connection(database) == NULL) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE c.type = ?1 ORDER BY co.name, c.name;",
        competition_select_sql
    );

    sqlite3_stmt *statement = NULL;
    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    sqlite3_free(sql);

    if (result != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_int(statement, 1, type);

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_competition(statement, &results[count]);
        }
        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}


int competition_repository_create(
    Database *database,
    const Competition *competition,
    int *created_id
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        competition == NULL ||
        competition->country_code[0] == '\0' ||
        competition->name[0] == '\0') {
        return SQLITE_MISUSE;
    }

    if (competition->type < COMPETITION_LEAGUE ||
        competition->type > COMPETITION_INTERNATIONAL ||
        competition->status < COMPETITION_ACTIVE ||
        competition->status > COMPETITION_HISTORICAL ||
        competition->division < 0) {
        return SQLITE_CONSTRAINT;
    }

    sqlite3 *connection = database_get_connection(database);
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "INSERT INTO competitions "
        "(country_id, name, type, division, status) "
        "SELECT id, ?1, ?2, ?3, ?4 "
        "FROM countries WHERE code = ?5;";

    int result = sqlite3_prepare_v2(
        connection,
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_text(
        statement, 1, competition->name, -1, SQLITE_TRANSIENT
    );

    sqlite3_bind_int(statement, 2, competition->type);
    sqlite3_bind_int(statement, 3, competition->division);
    sqlite3_bind_int(statement, 4, competition->status);

    sqlite3_bind_text(
        statement, 5, competition->country_code, -1, SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        if (sqlite3_changes(connection) == 0) {
            result = SQLITE_NOTFOUND;
        } else {
            if (created_id != NULL) {
                *created_id = (int)sqlite3_last_insert_rowid(connection);
            }

            result = SQLITE_OK;
        }
    }

    sqlite3_finalize(statement);
    return result;
}


int competition_repository_add_season(
    Database *database,
    int competition_id,
    const char *season_name,
    int is_current
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        competition_id <= 0 ||
        season_name == NULL ||
        season_name[0] == '\0' ||
        (is_current != 0 && is_current != 1)) {
        return SQLITE_MISUSE;
    }

    sqlite3 *connection = database_get_connection(database);

    int result = sqlite3_exec(
        connection,
        "BEGIN IMMEDIATE;",
        NULL,
        NULL,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_stmt *statement = NULL;

    if (is_current) {
        const char *update_sql =
            "UPDATE seasons "
            "SET is_current = 0 "
            "WHERE competition_id = ?1;";

        result = sqlite3_prepare_v2(
            connection,
            update_sql,
            -1,
            &statement,
            NULL
        );

        if (result == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, competition_id);

            result = sqlite3_step(statement);

            if (result == SQLITE_DONE) {
                result = SQLITE_OK;
            }
        }

        sqlite3_finalize(statement);
        statement = NULL;

        if (result != SQLITE_OK) {
            sqlite3_exec(
                connection,
                "ROLLBACK;",
                NULL,
                NULL,
                NULL
            );
            return result;
        }
    }

    const char *insert_sql =
        "INSERT INTO seasons "
        "(competition_id, name, is_current) "
        "VALUES (?1, ?2, ?3) "
        "ON CONFLICT(competition_id, name) "
        "DO UPDATE SET is_current = excluded.is_current;";

    result = sqlite3_prepare_v2(
        connection,
        insert_sql,
        -1,
        &statement,
        NULL
    );

    if (result == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, competition_id);

        sqlite3_bind_text(
            statement,
            2,
            season_name,
            -1,
            SQLITE_TRANSIENT
        );

        sqlite3_bind_int(statement, 3, is_current);

        result = sqlite3_step(statement);

        if (result == SQLITE_DONE) {
            result = SQLITE_OK;
        }
    }

    sqlite3_finalize(statement);

    if (result != SQLITE_OK) {
        sqlite3_exec(
            connection,
            "ROLLBACK;",
            NULL,
            NULL,
            NULL
        );
        return result;
    }

    result = sqlite3_exec(
        connection,
        "COMMIT;",
        NULL,
        NULL,
        NULL
    );

    if (result != SQLITE_OK) {
        sqlite3_exec(
            connection,
            "ROLLBACK;",
            NULL,
            NULL,
            NULL
        );
    }

    return result;
}


size_t competition_repository_get_international(
    Database *database,
    Competition *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL) {
        return 0;
    }

    const char *sql =
        "SELECT "
        "c.id, "
        "COALESCE(co.code, ''), "
        "c.name, "
        "c.type, "
        "c.division, "
        "c.status, "
        "COALESCE(s.name, '') "
        "FROM competitions c "
        "LEFT JOIN countries co ON co.id = c.country_id "
        "LEFT JOIN seasons s "
        "ON s.competition_id = c.id AND s.is_current = 1 "
        "WHERE c.country_id IS NULL "
        "ORDER BY c.name;";

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return 0;
    }

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_competition(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}

size_t competition_repository_get_by_confederation(
    Database *database,
    const char *confederation,
    Competition *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        confederation == NULL) {
        return 0;
    }

    const char *sql =
        "SELECT "
        "c.id, "
        "COALESCE(co.code, ''), "
        "c.name, "
        "c.type, "
        "c.division, "
        "c.status, "
        "COALESCE(s.name, ''), "
        "COALESCE(c.confederation, '') "
        "FROM competitions c "
        "LEFT JOIN countries co ON co.id = c.country_id "
        "LEFT JOIN seasons s "
        "ON s.competition_id = c.id AND s.is_current = 1 "
        "WHERE c.country_id IS NULL "
        "AND c.confederation = ?1 "
        "ORDER BY c.name;";

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_text(
        statement,
        1,
        confederation,
        -1,
        SQLITE_TRANSIENT
    );

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_competition(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}