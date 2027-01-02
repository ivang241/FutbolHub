
#include "sports/player_repository.h"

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

static void read_player(
    sqlite3_stmt *statement,
    Player *player
)
{
    memset(player, 0, sizeof(*player));

    player->id = sqlite3_column_int(statement, 0);

    copy_text(
        player->name,
        sizeof(player->name),
        sqlite3_column_text(statement, 1)
    );

    copy_text(
        player->first_name,
        sizeof(player->first_name),
        sqlite3_column_text(statement, 2)
    );

    copy_text(
        player->last_name,
        sizeof(player->last_name),
        sqlite3_column_text(statement, 3)
    );

    copy_text(
        player->date_of_birth,
        sizeof(player->date_of_birth),
        sqlite3_column_text(statement, 4)
    );

    copy_text(
        player->nationality_code,
        sizeof(player->nationality_code),
        sqlite3_column_text(statement, 5)
    );

    copy_text(
        player->position,
        sizeof(player->position),
        sqlite3_column_text(statement, 6)
    );

    copy_text(
        player->photo_url,
        sizeof(player->photo_url),
        sqlite3_column_text(statement, 7)
    );
}

static const char *player_select_sql =
    "SELECT "
    "p.id, "
    "p.name, "
    "COALESCE(p.first_name, ''), "
    "COALESCE(p.last_name, ''), "
    "COALESCE(p.date_of_birth, ''), "
    "COALESCE(c.code, ''), "
    "COALESCE(p.position, ''), "
    "COALESCE(p.photo_url, '') "
    "FROM players p "
    "LEFT JOIN countries c ON c.id = p.nationality_id ";


int player_repository_create(
    Database *database,
    const Player *player,
    int *created_id
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        player == NULL ||
        player->name[0] == '\0') {
        return SQLITE_MISUSE;
    }

    sqlite3 *connection = database_get_connection(database);
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "INSERT INTO players "
        "(name, first_name, last_name, date_of_birth, "
        "nationality_id, position, photo_url) "
        "VALUES ("
        "?1, ?2, ?3, ?4, "
        "(SELECT id FROM countries WHERE code = NULLIF(?5, '')), "
        "?6, ?7"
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
        player->name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2,
        player->first_name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 3,
        player->last_name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 4,
        player->date_of_birth,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 5,
        player->nationality_code,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 6,
        player->position,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 7,
        player->photo_url,
        -1,
        SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        if (created_id != NULL) {
            *created_id =
                (int)sqlite3_last_insert_rowid(connection);
        }

        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);

    return result;
}


int player_repository_update(
    Database *database,
    const Player *player
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        player == NULL ||
        player->id <= 0 ||
        player->name[0] == '\0') {
        return SQLITE_MISUSE;
    }

    sqlite3 *connection = database_get_connection(database);
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "UPDATE players SET "
        "name = ?1, "
        "first_name = ?2, "
        "last_name = ?3, "
        "date_of_birth = ?4, "
        "nationality_id = "
        "(SELECT id FROM countries WHERE code = NULLIF(?5, '')), "
        "position = ?6, "
        "photo_url = ?7 "
        "WHERE id = ?8;";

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
        player->name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 2,
        player->first_name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 3,
        player->last_name,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 4,
        player->date_of_birth,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 5,
        player->nationality_code,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 6,
        player->position,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_text(
        statement, 7,
        player->photo_url,
        -1,
        SQLITE_TRANSIENT
    );

    sqlite3_bind_int(statement, 8, player->id);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = sqlite3_changes(connection) > 0
            ? SQLITE_OK
            : SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}


int player_repository_get_by_id(
    Database *database,
    int id,
    Player *result_player
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        id <= 0 ||
        result_player == NULL) {
        return SQLITE_MISUSE;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE p.id = ?1 LIMIT 1;",
        player_select_sql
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
        read_player(statement, result_player);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}


size_t player_repository_get_all(
    Database *database,
    Player *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s ORDER BY p.name;",
        player_select_sql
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
            read_player(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}


size_t player_repository_get_by_team(
    Database *database,
    int team_id,
    int season_id,
    Player *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        team_id <= 0 ||
        season_id <= 0) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s "
        "INNER JOIN team_players tp ON tp.player_id = p.id "
        "WHERE tp.team_id = ?1 "
        "AND tp.season_id = ?2 "
        "ORDER BY p.name;",
        player_select_sql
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

    sqlite3_bind_int(statement, 1, team_id);
    sqlite3_bind_int(statement, 2, season_id);

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_player(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}


size_t player_repository_search(
    Database *database,
    const char *query,
    Player *results,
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
        "p.name LIKE ?1 COLLATE NOCASE "
        "OR p.first_name LIKE ?1 COLLATE NOCASE "
        "OR p.last_name LIKE ?1 COLLATE NOCASE "
        "ORDER BY p.name;",
        player_select_sql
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

    char pattern[242];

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
            read_player(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    return result == SQLITE_DONE
        ? (count < capacity ? count : capacity)
        : 0;
}
