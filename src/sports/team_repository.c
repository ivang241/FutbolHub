#include "sports/team_repository.h"

#include <stdio.h>
#include <string.h>

static void copy_text(
    char *destination,
    size_t capacity,
    const unsigned char *source
)
{
    if (destination == NULL || capacity == 0) {
        return;
    }

    snprintf(
        destination,
        capacity,
        "%s",
        source != NULL ? (const char *)source : ""
    );
}

static void read_team(
    sqlite3_stmt *statement,
    Team *team
)
{
    memset(team, 0, sizeof(*team));

    team->id = sqlite3_column_int(statement, 0);

    copy_text(
        team->country_code,
        sizeof(team->country_code),
        sqlite3_column_text(statement, 1)
    );

    copy_text(
        team->name,
        sizeof(team->name),
        sqlite3_column_text(statement, 2)
    );

    copy_text(
        team->short_name,
        sizeof(team->short_name),
        sqlite3_column_text(statement, 3)
    );

    copy_text(
        team->code,
        sizeof(team->code),
        sqlite3_column_text(statement, 4)
    );

    copy_text(
        team->logo_url,
        sizeof(team->logo_url),
        sqlite3_column_text(statement, 5)
    );

    team->founded = sqlite3_column_int(statement, 6);
}

static const char *team_select_sql =
    "SELECT "
    "t.id, "
    "COALESCE(c.code, ''), "
    "t.name, "
    "COALESCE(t.short_name, ''), "
    "COALESCE(t.code, ''), "
    "COALESCE(t.logo_url, ''), "
    "COALESCE(t.founded, 0) "
    "FROM teams t "
    "LEFT JOIN countries c ON c.id = t.country_id ";

int team_repository_create(
    Database *database,
    const Team *team,
    int *created_id
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        team == NULL ||
        team->name[0] == '\0') {
        return SQLITE_MISUSE;
    }

    if (team->founded < 0) {
        return SQLITE_CONSTRAINT;
    }

    sqlite3 *connection = database_get_connection(database);

    sqlite3_stmt *statement = NULL;

    const char *sql =
        "INSERT INTO teams "
        "(country_id, name, short_name, code, logo_url, founded) "
        "VALUES ("
        "(SELECT id FROM countries WHERE code = NULLIF(?1, '')), "
        "?2, ?3, ?4, ?5, ?6"
        ");";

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
        statement, 1,
        team->country_code,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2,
        team->name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 3,
        team->short_name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 4,
        team->code,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 5,
        team->logo_url,
        -1,
        SQLITE_TRANSIENT
    );

    if (team->founded > 0) {
        sqlite3_bind_int(statement, 6, team->founded);
    } else {
        sqlite3_bind_null(statement, 6);
    }

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        if (sqlite3_changes(connection) == 0) {
            result = SQLITE_NOTFOUND;
        } else {
            if (created_id != NULL) {
                *created_id =
                    (int)sqlite3_last_insert_rowid(connection);
            }

            result = SQLITE_OK;
        }
    }

    sqlite3_finalize(statement);

    return result;
}

int team_repository_update(
    Database *database,
    const Team *team
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        team == NULL ||
        team->id <= 0 ||
        team->name[0] == '\0') {
        return SQLITE_MISUSE;
    }

    if (team->founded < 0) {
        return SQLITE_CONSTRAINT;
    }

    sqlite3 *connection = database_get_connection(database);

    sqlite3_stmt *statement = NULL;

    const char *sql =
        "UPDATE teams SET "
        "country_id = "
        "(SELECT id FROM countries WHERE code = NULLIF(?1, '')), "
        "name = ?2, "
        "short_name = ?3, "
        "code = ?4, "
        "logo_url = ?5, "
        "founded = ?6 "
        "WHERE id = ?7;";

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
        statement, 1,
        team->country_code,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2,
        team->name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 3,
        team->short_name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 4,
        team->code,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 5,
        team->logo_url,
        -1,
        SQLITE_TRANSIENT
    );

    if (team->founded > 0) {
        sqlite3_bind_int(statement, 6, team->founded);
    } else {
        sqlite3_bind_null(statement, 6);
    }

    sqlite3_bind_int(statement, 7, team->id);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = sqlite3_changes(connection) > 0
            ? SQLITE_OK
            : SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

int team_repository_get_by_id(
    Database *database,
    int id,
    Team *result_team
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        id <= 0 ||
        result_team == NULL) {
        return SQLITE_MISUSE;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE t.id = ?1 LIMIT 1;",
        team_select_sql
    );

    if (sql == NULL) {
        return SQLITE_NOMEM;
    }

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
        read_team(statement, result_team);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

size_t team_repository_get_all(
    Database *database,
    Team *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s ORDER BY t.name;",
        team_select_sql
    );

    if (sql == NULL) {
        return 0;
    }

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
            read_team(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}

size_t team_repository_get_by_country(
    Database *database,
    const char *country_code,
    Team *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        country_code == NULL) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE c.code = ?1 ORDER BY t.name;",
        team_select_sql
    );

    if (sql == NULL) {
        return 0;
    }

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

    sqlite3_bind_text(
        statement,
        1,
        country_code,
        -1,
        SQLITE_TRANSIENT
    );

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_team(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}

size_t team_repository_search(
    Database *database,
    const char *query,
    Team *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        query == NULL ||
        query[0] == '\0') {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE "
        "t.name LIKE ?1 COLLATE NOCASE "
        "OR t.short_name LIKE ?1 COLLATE NOCASE "
        "OR t.code LIKE ?1 COLLATE NOCASE "
        "ORDER BY t.name;",
        team_select_sql
    );

    if (sql == NULL) {
        return 0;
    }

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

    char pattern[202];

    snprintf(
        pattern,
        sizeof(pattern),
        "%%%s%%",
        query
    );

    sqlite3_bind_text(
        statement,
        1,
        pattern,
        -1,
        SQLITE_TRANSIENT
    );

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_team(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}