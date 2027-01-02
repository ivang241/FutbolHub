
#include "sports/match_repository.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>

static const Match demo_matches[] = {
    {
        .id = 5,
        .competition = "LIGA MX",
        .match_date = "2026-12-30",
        .home_team = "América",
        .away_team = "Chivas",
        .home_score = 0,
        .away_score = 0,
        .start_time = "20:00",
        .status = MATCH_SCHEDULED
    },
    {
        .id = 6,
        .competition = "PREMIER LEAGUE",
        .match_date = "2026-12-30",
        .home_team = "Manchester City",
        .away_team = "Liverpool",
        .home_score = 1,
        .away_score = 1,
        .start_time = "15:30",
        .status = MATCH_LIVE
    },
    {
        .id = 7,
        .competition = "CHAMPIONS LEAGUE",
        .match_date = "2026-12-31",
        .home_team = "Real Madrid",
        .away_team = "Bayern München",
        .home_score = 0,
        .away_score = 0,
        .start_time = "14:00",
        .status = MATCH_SCHEDULED
    },
    {
        .id = 8,
        .competition = "LA LIGA",
        .match_date = "2026-12-29",
        .home_team = "Barcelona",
        .away_team = "Atlético de Madrid",
        .home_score = 2,
        .away_score = 1,
        .start_time = "18:00",
        .status = MATCH_FINISHED
    }
};

#define DEMO_MATCH_COUNT \
    (sizeof(demo_matches) / sizeof(demo_matches[0]))

static const char *select_sql =
    "SELECT "
    "m.id, "
    "m.competition_id, "
    "COALESCE(m.season_id, 0), "
    "COALESCE(m.matchday_id, 0), "
    "m.home_team_id, "
    "m.away_team_id, "
    "COALESCE(c.name, ''), "
    "m.match_date, "
    "COALESCE(m.start_time, ''), "
    "COALESCE(ht.name, ''), "
    "COALESCE(at.name, ''), "
    "COALESCE(m.home_score, 0), "
    "COALESCE(m.away_score, 0), "
    "m.status, "
    "COALESCE(m.venue, ''), "
    "COALESCE(m.provider, '') "
    "FROM matches m "
    "LEFT JOIN competitions c ON c.id = m.competition_id "
    "LEFT JOIN teams ht ON ht.id = m.home_team_id "
    "LEFT JOIN teams at ON at.id = m.away_team_id ";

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

static void read_match(sqlite3_stmt *statement, Match *match)
{
    memset(match, 0, sizeof(*match));

    match->id = sqlite3_column_int(statement, 0);
    match->competition_id = sqlite3_column_int(statement, 1);
    match->season_id = sqlite3_column_int(statement, 2);
    match->matchday_id = sqlite3_column_int(statement, 3);
    match->home_team_id = sqlite3_column_int(statement, 4);
    match->away_team_id = sqlite3_column_int(statement, 5);

    copy_text(match->competition, sizeof(match->competition),
        sqlite3_column_text(statement, 6));

    copy_text(match->match_date, sizeof(match->match_date),
        sqlite3_column_text(statement, 7));

    copy_text(match->start_time, sizeof(match->start_time),
        sqlite3_column_text(statement, 8));

    copy_text(match->home_team, sizeof(match->home_team),
        sqlite3_column_text(statement, 9));

    copy_text(match->away_team, sizeof(match->away_team),
        sqlite3_column_text(statement, 10));

    match->home_score = sqlite3_column_int(statement, 11);
    match->away_score = sqlite3_column_int(statement, 12);
    match->status = (MatchStatus)sqlite3_column_int(statement, 13);

    copy_text(match->venue, sizeof(match->venue),
        sqlite3_column_text(statement, 14));

    copy_text(match->provider, sizeof(match->provider),
        sqlite3_column_text(statement, 15));
}


int match_repository_create(
    Database *database,
    const Match *match,
    int *created_id
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        match == NULL ||
        match->competition_id <= 0 ||
        match->home_team_id <= 0 ||
        match->away_team_id <= 0 ||
        match->home_team_id == match->away_team_id ||
        match->match_date[0] == '\0') {
        return SQLITE_MISUSE;
    }

    const char *sql =
        "INSERT INTO matches ("
        "competition_id, season_id, matchday_id, "
        "home_team_id, away_team_id, match_date, "
        "start_time, home_score, away_score, "
        "status, venue, provider"
        ") VALUES ("
        "?1, NULLIF(?2, 0), NULLIF(?3, 0), "
        "?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12"
        ");";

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

    sqlite3_bind_int(statement, 1, match->competition_id);
    sqlite3_bind_int(statement, 2, match->season_id);
    sqlite3_bind_int(statement, 3, match->matchday_id);
    sqlite3_bind_int(statement, 4, match->home_team_id);
    sqlite3_bind_int(statement, 5, match->away_team_id);

    sqlite3_bind_text(statement, 6, match->match_date,
        -1, SQLITE_TRANSIENT);

    sqlite3_bind_text(statement, 7, match->start_time,
        -1, SQLITE_TRANSIENT);

    if (match->home_score >= 0 &&
        match->away_score >= 0 &&
        match->status != MATCH_SCHEDULED) {
        sqlite3_bind_int(statement, 8, match->home_score);
        sqlite3_bind_int(statement, 9, match->away_score);
    } else {
        sqlite3_bind_null(statement, 8);
        sqlite3_bind_null(statement, 9);
    }

    sqlite3_bind_int(statement, 10, match->status);

    sqlite3_bind_text(statement, 11, match->venue,
        -1, SQLITE_TRANSIENT);

    sqlite3_bind_text(statement, 12, match->provider,
        -1, SQLITE_TRANSIENT);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        if (created_id != NULL) {
            *created_id = (int)sqlite3_last_insert_rowid(
                database_get_connection(database)
            );
        }

        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);

    return result;
}

int match_repository_update(
    Database *database,
    const Match *match
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        match == NULL ||
        match->id <= 0 ||
        match->competition_id <= 0 ||
        match->home_team_id <= 0 ||
        match->away_team_id <= 0 ||
        match->home_team_id == match->away_team_id) {
        return SQLITE_MISUSE;
    }

    const char *sql =
        "UPDATE matches SET "
        "competition_id = ?1, "
        "season_id = NULLIF(?2, 0), "
        "matchday_id = NULLIF(?3, 0), "
        "home_team_id = ?4, "
        "away_team_id = ?5, "
        "match_date = ?6, "
        "start_time = ?7, "
        "home_score = ?8, "
        "away_score = ?9, "
        "status = ?10, "
        "venue = ?11, "
        "provider = ?12 "
        "WHERE id = ?13;";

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

    sqlite3_bind_int(statement, 1, match->competition_id);
    sqlite3_bind_int(statement, 2, match->season_id);
    sqlite3_bind_int(statement, 3, match->matchday_id);
    sqlite3_bind_int(statement, 4, match->home_team_id);
    sqlite3_bind_int(statement, 5, match->away_team_id);

    sqlite3_bind_text(statement, 6, match->match_date,
        -1, SQLITE_TRANSIENT);

    sqlite3_bind_text(statement, 7, match->start_time,
        -1, SQLITE_TRANSIENT);

    if (match->status == MATCH_SCHEDULED) {
        sqlite3_bind_null(statement, 8);
        sqlite3_bind_null(statement, 9);
    } else {
        sqlite3_bind_int(statement, 8, match->home_score);
        sqlite3_bind_int(statement, 9, match->away_score);
    }

    sqlite3_bind_int(statement, 10, match->status);

    sqlite3_bind_text(statement, 11, match->venue,
        -1, SQLITE_TRANSIENT);

    sqlite3_bind_text(statement, 12, match->provider,
        -1, SQLITE_TRANSIENT);

    sqlite3_bind_int(statement, 13, match->id);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = sqlite3_changes(
            database_get_connection(database)
        ) > 0 ? SQLITE_OK : SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

int match_repository_get_by_id_db(
    Database *database,
    int id,
    Match *match
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        id <= 0 ||
        match == NULL) {
        return SQLITE_MISUSE;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE m.id = ?1 LIMIT 1;",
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

    sqlite3_bind_int(statement, 1, id);

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        read_match(statement, match);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

static size_t query_matches(
    Database *database,
    const char *sql,
    const char *text_parameter,
    int int_parameter_1,
    int int_parameter_2,
    Match *results,
    size_t capacity
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL) {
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

    if (result != SQLITE_OK) {
        return 0;
    }

    if (text_parameter != NULL) {
        sqlite3_bind_text(
            statement, 1, text_parameter, -1, SQLITE_TRANSIENT
        );
    }

    if (int_parameter_1 != -1) {
        sqlite3_bind_int(statement, 1, int_parameter_1);
    }

    if (int_parameter_2 != -1) {
        sqlite3_bind_int(statement, 2, int_parameter_2);
    }

    size_t count = 0;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (results != NULL && count < capacity) {
            read_match(statement, &results[count]);
        }
        count++;
    }

    sqlite3_finalize(statement);

    if (result != SQLITE_DONE) {
        return 0;
    }

    return count < capacity ? count : capacity;
}

size_t match_repository_get_all_db(
    Database *database,
    Match *results,
    size_t capacity
)
{
    char *sql = sqlite3_mprintf(
        "%s ORDER BY m.match_date, m.start_time;",
        select_sql
    );

    if (sql == NULL) {
        return 0;
    }

    size_t count = query_matches(
        database, sql, NULL, -1, -1, results, capacity
    );

    sqlite3_free(sql);

    return count;
}

size_t match_repository_get_by_competition(
    Database *database,
    int competition_id,
    int season_id,
    Match *results,
    size_t capacity
)
{
    if (competition_id <= 0) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE m.competition_id = ?1 "
        "AND (?2 = 0 OR m.season_id = ?2) "
        "ORDER BY m.match_date, m.start_time;",
        select_sql
    );

    if (sql == NULL) {
        return 0;
    }

    size_t count = query_matches(
        database, sql, NULL,
        competition_id, season_id,
        results, capacity
    );

    sqlite3_free(sql);

    return count;
}

size_t match_repository_get_by_date_db(
    Database *database,
    const char *date,
    Match *results,
    size_t capacity
)
{
    if (date == NULL) {
        return 0;
    }

    char *sql = sqlite3_mprintf(
        "%s WHERE m.match_date = ?1 "
        "ORDER BY m.start_time;",
        select_sql
    );

    if (sql == NULL) {
        return 0;
    }

    size_t count = query_matches(
        database, sql, date, -1, -1, results, capacity
    );

    sqlite3_free(sql);

    return count;
}

size_t match_repository_get_by_status_db(
    Database *database,
    MatchStatus status,
    Match *results,
    size_t capacity
)
{
    char *sql = sqlite3_mprintf(
        "%s WHERE m.status = ?1 "
        "ORDER BY m.match_date, m.start_time;",
        select_sql
    );

    if (sql == NULL) {
        return 0;
    }

    size_t count = query_matches(
        database, sql, NULL, (int)status, -1,
        results, capacity
    );

    sqlite3_free(sql);

    return count;
}

size_t match_repository_search_db(
    Database *database,
    const char *query,
    Match *results,
    size_t capacity
)
{
    if (query == NULL || query[0] == '\0') {
        return 0;
    }

    char pattern[256];

    snprintf(pattern, sizeof(pattern), "%%%s%%", query);

    char *sql = sqlite3_mprintf(
        "%s WHERE "
        "ht.name LIKE ?1 COLLATE NOCASE OR "
        "at.name LIKE ?1 COLLATE NOCASE OR "
        "c.name LIKE ?1 COLLATE NOCASE "
        "ORDER BY m.match_date, m.start_time;",
        select_sql
    );

    if (sql == NULL) {
        return 0;
    }

    size_t count = query_matches(
        database, sql, pattern, -1, -1,
        results, capacity
    );

    sqlite3_free(sql);

    return count;
}

int match_repository_delete(Database *database, int id)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        id <= 0) {
        return SQLITE_MISUSE;
    }

    sqlite3_stmt *statement = NULL;

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        "DELETE FROM matches WHERE id = ?1;",
        -1,
        &statement,
        NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(statement, 1, id);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = sqlite3_changes(
            database_get_connection(database)
        ) > 0 ? SQLITE_OK : SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

/* Repositorio anterior de demostración */

const Match *match_repository_get_all(size_t *count)
{
    if (count != NULL) {
        *count = DEMO_MATCH_COUNT;
    }

    return demo_matches;
}

const Match *match_repository_get_by_id(int id)
{
    for (size_t i = 0; i < DEMO_MATCH_COUNT; i++) {
        if (demo_matches[i].id == id) {
            return &demo_matches[i];
        }
    }

    return NULL;
}

size_t match_repository_get_by_status(
    MatchStatus status,
    const Match **results,
    size_t capacity
)
{
    if (results == NULL || capacity == 0) {
        return 0;
    }

    size_t found = 0;

    for (size_t i = 0; i < DEMO_MATCH_COUNT; i++) {
        if (demo_matches[i].status == status) {
            if (found < capacity) {
                results[found] = &demo_matches[i];
            }
            found++;
        }
    }

    return found < capacity ? found : capacity;
}

static int contains_ignore_case(
    const char *text,
    const char *query
)
{
    if (text == NULL || query == NULL) {
        return 0;
    }

    size_t text_length = strlen(text);
    size_t query_length = strlen(query);

    if (query_length == 0) {
        return 1;
    }

    if (query_length > text_length) {
        return 0;
    }

    for (size_t i = 0; i <= text_length - query_length; i++) {
        size_t j = 0;

        while (j < query_length &&
            tolower((unsigned char)text[i + j]) ==
            tolower((unsigned char)query[j])) {
            j++;
        }

        if (j == query_length) {
            return 1;
        }
    }

    return 0;
}

size_t match_repository_search(
    const char *query,
    const Match **results,
    size_t capacity
)
{
    if (query == NULL || results == NULL || capacity == 0) {
        return 0;
    }

    size_t found = 0;

    for (size_t i = 0; i < DEMO_MATCH_COUNT; i++) {
        if (
            contains_ignore_case(demo_matches[i].home_team, query) ||
            contains_ignore_case(demo_matches[i].away_team, query) ||
            contains_ignore_case(demo_matches[i].competition, query)
        ) {
            if (found < capacity) {
                results[found] = &demo_matches[i];
            }
            found++;
        }
    }

    return found < capacity ? found : capacity;
}

size_t match_repository_get_by_date(
    const char *date,
    const Match **results,
    size_t capacity
)
{
    if (date == NULL || results == NULL || capacity == 0) {
        return 0;
    }

    size_t found = 0;

    for (size_t i = 0; i < DEMO_MATCH_COUNT; i++) {
        if (strcmp(demo_matches[i].match_date, date) == 0) {
            if (found < capacity) {
                results[found] = &demo_matches[i];
            }
            found++;
        }
    }

    return found < capacity ? found : capacity;
}
