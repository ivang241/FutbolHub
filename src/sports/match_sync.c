
#include "sports/match_sync.h"

#include "sports/match.h"
#include "sports/match_repository.h"

#include "database/provider_mapping_repository.h"

#include "api/api_parser.h"
#include "api/api_mappers.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sqlite3.h>

static int resolve_mapping(
    Database *database,
    const char *provider,
    const char *type,
    int external_id,
    int *internal_id
)
{
    char external[32];

    snprintf(external, sizeof(external), "%d", external_id);

    ProviderMapping mapping = {0};

    int result = provider_mapping_repository_get_by_external_id(
        database,
        provider,
        type,
        external,
        &mapping
    );

    if (result == SQLITE_OK) {
        *internal_id = mapping.entity_id;
    }

    return result;
}

static int resolve_season(
    Database *database,
    int competition_id,
    int year,
    int *season_id
)
{
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT id FROM seasons "
        "WHERE competition_id = ?1 "
        "AND name = ?2 "
        "LIMIT 1;";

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

    char year_text[16];

    snprintf(year_text, sizeof(year_text), "%d", year);

    sqlite3_bind_int(statement, 1, competition_id);
    sqlite3_bind_text(
        statement, 2, year_text, -1, SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        *season_id = sqlite3_column_int(statement, 0);
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

static MatchStatus map_match_status(const char *status)
{
    if (strcmp(status, "FT") == 0 ||
        strcmp(status, "AET") == 0 ||
        strcmp(status, "PEN") == 0) {
        return MATCH_FINISHED;
    }

    if (strcmp(status, "PST") == 0 ||
        strcmp(status, "CANC") == 0 ||
        strcmp(status, "ABD") == 0) {
        return MATCH_POSTPONED;
    }

    if (strcmp(status, "HT") == 0) {
        return MATCH_HALFTIME;
    }

    if (strcmp(status, "1H") == 0 ||
        strcmp(status, "2H") == 0 ||
        strcmp(status, "ET") == 0 ||
        strcmp(status, "LIVE") == 0 ||
        strcmp(status, "BT") == 0 ||
        strcmp(status, "P") == 0) {
        return MATCH_LIVE;
    }

    return MATCH_SCHEDULED;
}

static int read_match_time(
    const char *datetime,
    char *destination,
    size_t capacity
)
{
    if (datetime == NULL ||
        destination == NULL ||
        capacity == 0 ||
        strlen(datetime) < 16) {
        return SQLITE_MISMATCH;
    }

    /* ISO-8601: YYYY-MM-DDTHH:MM:SS... */
    snprintf(destination, capacity, "%.5s", datetime + 11);

    return SQLITE_OK;
}

int match_sync_apply_json(
    Database *database,
    const char *provider,
    const char *json,
    MatchSyncStats *stats
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        provider[0] == '\0' ||
        json == NULL ||
        stats == NULL) {
        return SQLITE_MISUSE;
    }

    memset(stats, 0, sizeof(*stats));

    int result = database_execute(database, "BEGIN IMMEDIATE;");

    if (result != SQLITE_OK) {
        return result;
    }

    ApiParsedResponse parsed = {0};

    if (api_parser_parse(json, &parsed) != 0) {
        api_parser_cleanup(&parsed);
        database_execute(database, "ROLLBACK;");
        return SQLITE_MISMATCH;
    }

    if (parsed.errors != NULL &&
        json_object_get_type(parsed.errors) == json_type_object &&
        json_object_object_length(parsed.errors) > 0) {
        api_parser_cleanup(&parsed);
        database_execute(database, "ROLLBACK;");
        return SQLITE_ERROR;
    }

    if (parsed.response == NULL ||
        !json_object_is_type(parsed.response, json_type_array)) {
        api_parser_cleanup(&parsed);
        database_execute(database, "ROLLBACK;");
        return SQLITE_MISMATCH;
    }

    size_t total = json_object_array_length(parsed.response);

    for (size_t i = 0; i < total; i++) {
        struct json_object *item =
            json_object_array_get_idx(parsed.response, i);

        ApiMatch api_match = {0};

        if (api_mapper_read_match(item, &api_match) != 0) {
            result = SQLITE_MISMATCH;
            stats->failed++;
            break;
        }

        stats->received++;

        int competition_id = 0;
        int home_team_id = 0;
        int away_team_id = 0;
        int season_id = 0;

        result = resolve_mapping(
            database,
            provider,
            "competition",
            api_match.competition_external_id,
            &competition_id
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        result = resolve_mapping(
            database,
            provider,
            "team",
            api_match.home_team_external_id,
            &home_team_id
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        result = resolve_mapping(
            database,
            provider,
            "team",
            api_match.away_team_external_id,
            &away_team_id
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        result = resolve_season(
            database,
            competition_id,
            api_match.season_year,
            &season_id
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        Match match = {0};

        match.competition_id = competition_id;
        match.season_id = season_id;
        match.home_team_id = home_team_id;
        match.away_team_id = away_team_id;

        snprintf(
            match.match_date,
            sizeof(match.match_date),
            "%s",
            api_match.match_date
        );

        result = read_match_time(
            api_match.start_time,
            match.start_time,
            sizeof(match.start_time)
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        match.status = map_match_status(api_match.status);

        match.home_score = api_match.has_score
            ? api_match.home_score : 0;

        match.away_score = api_match.has_score
            ? api_match.away_score : 0;

        snprintf(
            match.venue,
            sizeof(match.venue),
            "%s",
            api_match.venue
        );

        snprintf(
            match.provider,
            sizeof(match.provider),
            "%s",
            provider
        );

        char external_id[32];

        snprintf(
            external_id,
            sizeof(external_id),
            "%d",
            api_match.external_id
        );

        ProviderMapping mapping = {0};

        result = provider_mapping_repository_get_by_external_id(
            database,
            provider,
            "match",
            external_id,
            &mapping
        );

        if (result == SQLITE_OK) {
            match.id = mapping.entity_id;

            result = match_repository_update(database, &match);

            if (result == SQLITE_OK) {
                stats->updated++;
            }
        } else if (result == SQLITE_NOTFOUND) {
            int match_id = 0;

            result = match_repository_create(
                database,
                &match,
                &match_id
            );

            if (result == SQLITE_OK) {
                ProviderMapping new_mapping = {0};

                snprintf(
                    new_mapping.provider,
                    sizeof(new_mapping.provider),
                    "%s",
                    provider
                );

                snprintf(
                    new_mapping.entity_type,
                    sizeof(new_mapping.entity_type),
                    "match"
                );

                new_mapping.entity_id = match_id;

                snprintf(
                    new_mapping.external_id,
                    sizeof(new_mapping.external_id),
                    "%s",
                    external_id
                );

                result = provider_mapping_repository_save(
                    database,
                    &new_mapping
                );

                if (result == SQLITE_OK) {
                    stats->created++;
                }
            }
        }

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }
    }

    api_parser_cleanup(&parsed);

    if (result == SQLITE_OK) {
        result = database_execute(database, "COMMIT;");

        if (result != SQLITE_OK) {
            database_execute(database, "ROLLBACK;");
        }
    } else {
        database_execute(database, "ROLLBACK;");
    }

    return result;
}

int match_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id,
    int season_year,
    MatchSyncStats *stats
)
{
    if (database == NULL ||
        client == NULL ||
        !client->initialized ||
        provider == NULL ||
        competition_id <= 0 ||
        season_year <= 0 ||
        stats == NULL) {
        return SQLITE_MISUSE;
    }

    ProviderMapping mapping = {0};

    int result = provider_mapping_repository_get(
        database,
        provider,
        "competition",
        competition_id,
        &mapping
    );

    if (result != SQLITE_OK) {
        return result;
    }

    char endpoint[192];

    snprintf(
        endpoint,
        sizeof(endpoint),
        "/fixtures?league=%s&season=%d",
        mapping.external_id,
        season_year
    );

    ApiResponse response = {0};

    result = api_client_get(client, endpoint, &response);

    if (result != 0) {
        api_response_free(&response);
        return SQLITE_IOERR;
    }

    if (response.http_status != 200 || response.body == NULL) {
        api_response_free(&response);
        return SQLITE_ERROR;
    }

    result = match_sync_apply_json(
        database,
        provider,
        response.body,
        stats
    );

    api_response_free(&response);

    return result;
}
