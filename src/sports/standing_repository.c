
#include "sports/standing_repository.h"

#include <sqlite3.h>
#include <string.h>

static void read_standing(
    sqlite3_stmt *statement,
    Standing *standing
)
{
    memset(standing, 0, sizeof(*standing));

    standing->id = sqlite3_column_int(statement, 0);
    standing->season_id = sqlite3_column_int(statement, 1);
    standing->team_id = sqlite3_column_int(statement, 2);
    standing->position = sqlite3_column_int(statement, 3);
    standing->played = sqlite3_column_int(statement, 4);
    standing->won = sqlite3_column_int(statement, 5);
    standing->drawn = sqlite3_column_int(statement, 6);
    standing->lost = sqlite3_column_int(statement, 7);
    standing->goals_for = sqlite3_column_int(statement, 8);
    standing->goals_against = sqlite3_column_int(statement, 9);
    standing->goal_difference = sqlite3_column_int(statement, 10);
    standing->points = sqlite3_column_int(statement, 11);
}

static const char *select_sql =
    "SELECT "
    "id, season_id, team_id, position, played, won, drawn, lost, "
    "goals_for, goals_against, goal_difference, points "
    "FROM standings ";

int standing_repository_save(
    Database *database,
    const Standing *standing
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        standing == NULL ||
        standing->season_id <= 0 ||
        standing->team_id <= 0 ||
        standing->position <= 0) {
        return SQLITE_MISUSE;
    }

    if (standing->played < 0 ||
        standing->won < 0 ||
        standing->drawn < 0 ||
        standing->lost < 0 ||
        standing->goals_for < 0 ||
        standing->goals_against < 0 ||
        standing->points < 0) {
        return SQLITE_CONSTRAINT;
    }

    if (standing->won + standing->drawn + standing->lost !=
        standing->played) {
        return SQLITE_CONSTRAINT;
    }

    if (standing->goal_difference !=
        standing->goals_for - standing->goals_against) {
        return SQLITE_CONSTRAINT;
    }

    const char *sql =
        "INSERT INTO standings ("
        "season_id, team_id, position, played, won, drawn, lost, "
        "goals_for, goals_against, goal_difference, points, updated_at"
        ") VALUES ("
        "?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, "
        "CURRENT_TIMESTAMP"
        ") "
        "ON CONFLICT(season_id, team_id) DO UPDATE SET "
        "position = excluded.position, "
        "played = excluded.played, "
        "won = excluded.won, "
        "drawn = excluded.drawn, "
        "lost = excluded.lost, "
        "goals_for = excluded.goals_for, "
        "goals_against = excluded.goals_against, "
        "goal_difference = excluded.goal_difference, "
        "points = excluded.points, "
        "updated_at = CURRENT_TIMESTAMP;";

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql,
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(statement, 1, standing->season_id);
    sqlite3_bind_int(statement, 2, standing->team_id);
    sqlite3_bind_int(statement, 3, standing->position);
    sqlite3_bind_int(statement, 4, standing->played);
    sqlite3_bind_int(statement, 5, standing->won);
    sqlite3_bind_int(statement, 6, standing->drawn);
    sqlite3_bind_int(statement, 7, standing->lost);
    sqlite3_bind_int(statement, 8, standing->goals_for);
    sqlite3_bind_int(statement, 9, standing->goals_against);
    sqlite3_bind_int(statement, 10, standing->goal_difference);
    sqlite3_bind_int(statement, 11, standing->points);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);

    return result;
}

int standing_repository_get_by_team(
    Database *database,
    int season_id,
    int team_id,
    Standing *result_standing
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        season_id <= 0 ||
        team_id <= 0 ||
        result_standing == NULL) {
        return SQLITE_MISUSE;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE season_id = ?1 AND team_id = ?2 LIMIT 1;",
        select_sql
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

    sqlite3_bind_int(statement, 1, season_id);
    sqlite3_bind_int(statement, 2, team_id);

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        read_standing(statement, result_standing);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

size_t standing_repository_get_by_season(
    Database *database,
    int season_id,
    Standing *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        season_id <= 0) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE season_id = ?1 "
        "ORDER BY position ASC, points DESC, goal_difference DESC, "
        "goals_for DESC;",
        select_sql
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

    sqlite3_bind_int(statement, 1, season_id);

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_standing(statement, &results[count]);
        }

        count++;
    }

    sqlite3_finalize(statement);

    if (result != SQLITE_DONE) {
        return 0;
    }

    return count < capacity ? count : capacity;
}

int standing_repository_delete_by_season(
    Database *database,
    int season_id
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        season_id <= 0) {
        return SQLITE_MISUSE;
    }

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        "DELETE FROM standings WHERE season_id = ?1;",
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(statement, 1, season_id);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);

    return result;
}
