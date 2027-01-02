
#include "sports/standing_sync.h"

#include "sports/standing.h"
#include "sports/standing_repository.h"

#include "database/provider_mapping_repository.h"

#include "api/api_parser.h"
#include "api/api_standings_mapper.h"

#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int resolve_team_id(
    Database *database,
    const char *provider,
    int external_team_id,
    int *team_id
)
{
    char external_id[32];

    snprintf(
        external_id,
        sizeof(external_id),
        "%d",
        external_team_id
    );

    ProviderMapping mapping;

    int result = provider_mapping_repository_get_by_external_id(
        database,
        provider,
        "team",
        external_id,
        &mapping
    );

    if (result != SQLITE_OK) {
        return result;
    }

    *team_id = mapping.entity_id;

    return *team_id > 0 ? SQLITE_OK : SQLITE_NOTFOUND;
}

static int validate_season(
    Database *database,
    int competition_id,
    int season_id,
    int season_year
)
{
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT 1 "
        "FROM seasons "
        "WHERE id = ?1 "
        "AND competition_id = ?2 "
        "AND CAST(name AS INTEGER) = ?3 "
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

    sqlite3_bind_int(statement, 1, season_id);
    sqlite3_bind_int(statement, 2, competition_id);
    sqlite3_bind_int(statement, 3, season_year);

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

static int resolve_competition_external_id(
    Database *database,
    const char *provider,
    int competition_id,
    int *external_id
)
{
    ProviderMapping mapping;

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

    char *end = NULL;
    long value = strtol(mapping.external_id, &end, 10);

    if (end == mapping.external_id ||
        *end != '\0' ||
        value <= 0 ||
        value > 2147483647L) {
        return SQLITE_MISMATCH;
    }

    *external_id = (int)value;

    return SQLITE_OK;
}

int standing_sync_apply_json(
    Database *database,
    const char *provider,
    int competition_id,
    int season_id,
    const char *json,
    StandingSyncStats *stats
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        provider[0] == '\0' ||
        competition_id <= 0 ||
        season_id <= 0 ||
        json == NULL ||
        json[0] == '\0' ||
        stats == NULL) {
        return SQLITE_MISUSE;
    }

    memset(stats, 0, sizeof(*stats));

    sqlite3 *connection = database_get_connection(database);

    int result = database_execute(database, "BEGIN IMMEDIATE;");

    if (result != SQLITE_OK) {
        return result;
    }

    ApiParsedResponse parsed;

    memset(&parsed, 0, sizeof(parsed));

    int transaction_active = 1;

    int competition_external_id = 0;

    result = resolve_competition_external_id(
        database,
        provider,
        competition_id,
        &competition_external_id
    );

    if (result != SQLITE_OK) {
        goto cleanup;
    }

    /*
     * El año se obtiene del JSON posteriormente.
     * Primero se valida que la temporada pertenezca
     * realmente a la competición.
     */
    sqlite3_stmt *season_statement = NULL;

    result = sqlite3_prepare_v2(
        connection,
        "SELECT 1 FROM seasons "
        "WHERE id = ?1 AND competition_id = ?2 LIMIT 1;",
        -1,
        &season_statement,
        NULL
    );

    if (result != SQLITE_OK) {
        goto cleanup;
    }

    sqlite3_bind_int(season_statement, 1, season_id);
    sqlite3_bind_int(season_statement, 2, competition_id);

    int season_step = sqlite3_step(season_statement);

    sqlite3_finalize(season_statement);

    if (season_step == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
        goto cleanup;
    }

    if (season_step != SQLITE_ROW) {
        result = season_step;
        goto cleanup;
    }

    result = api_parser_parse(json, &parsed);

    if (result != 0) {
        result = SQLITE_MISMATCH;
        goto cleanup;
    }

    if (parsed.errors != NULL) {
    enum json_type error_type =
        json_object_get_type(parsed.errors);

    if (error_type == json_type_object) {
        if (json_object_object_length(parsed.errors) > 0) {
            result = SQLITE_ERROR;
            goto cleanup;
        }
    }
    else if (error_type == json_type_array) {
        if (json_object_array_length(parsed.errors) > 0) {
            result = SQLITE_ERROR;
            goto cleanup;
        }
    }
    else {
        result = SQLITE_MISMATCH;
        goto cleanup;
    }
}

    if (parsed.response == NULL ||
        !json_object_is_type(parsed.response, json_type_array)) {
        result = SQLITE_MISMATCH;
        goto cleanup;
    }

    if (json_object_array_length(parsed.response) != 1) {
        result = SQLITE_MISMATCH;
        goto cleanup;
    }

    struct json_object *item =
        json_object_array_get_idx(parsed.response, 0);

    ApiStandings api_standings;

    if (api_standings_mapper_read(item, &api_standings) != 0) {
        result = SQLITE_MISMATCH;
        goto cleanup;
    }

    if (api_standings.external_league_id != competition_external_id) {
        result = SQLITE_MISMATCH;
        goto cleanup;
    }

    result = validate_season(
        database,
        competition_id,
        season_id,
        api_standings.season_year
    );

    if (result != SQLITE_OK) {
        goto cleanup;
    }

    stats->received = api_standings.standing_count;

    /*
     * Validar y resolver todos los equipos antes de borrar
     * la clasificación anterior.
     */
    Standing local_standings[API_STANDINGS_MAX_TEAMS];

    for (size_t i = 0; i < api_standings.standing_count; i++) {
        ApiStanding *source = &api_standings.standings[i];

        Standing *destination = &local_standings[i];

        memset(destination, 0, sizeof(*destination));

        destination->season_id = season_id;
        destination->position = source->position;
        destination->played = source->played;
        destination->won = source->won;
        destination->drawn = source->drawn;
        destination->lost = source->lost;
        destination->goals_for = source->goals_for;
        destination->goals_against = source->goals_against;
        destination->goal_difference = source->goal_difference;
        destination->points = source->points;

        result = resolve_team_id(
            database,
            provider,
            source->external_team_id,
            &destination->team_id
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            goto cleanup;
        }

        /*
         * Evitar equipos repetidos y posiciones repetidas.
         */
        for (size_t j = 0; j < i; j++) {
            if (local_standings[j].team_id == destination->team_id ||
                local_standings[j].position == destination->position) {
                result = SQLITE_CONSTRAINT;
                stats->failed++;
                goto cleanup;
            }
        }
    }

    result = standing_repository_delete_by_season(
        database,
        season_id
    );

    if (result != SQLITE_OK) {
        goto cleanup;
    }

    for (size_t i = 0; i < api_standings.standing_count; i++) {
        result = standing_repository_save(
            database,
            &local_standings[i]
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            goto cleanup;
        }

        stats->saved++;
    }

cleanup:

    api_parser_cleanup(&parsed);

    if (result == SQLITE_OK) {
        int commit_result = database_execute(
            database,
            "COMMIT;"
        );

        if (commit_result == SQLITE_OK) {
            transaction_active = 0;
        } else {
            result = commit_result;
        }
    }

    if (transaction_active) {
        database_execute(database, "ROLLBACK;");
    }

    if (result != SQLITE_OK) {
        stats->saved = 0;
    }

    return result;
}

int standing_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id,
    int season_id,
    int season_year,
    StandingSyncStats *stats
)
{
    if (database == NULL ||
        client == NULL ||
        !client->initialized ||
        provider == NULL ||
        competition_id <= 0 ||
        season_id <= 0 ||
        season_year <= 0 ||
        stats == NULL) {
        return SQLITE_MISUSE;
    }

    memset(stats, 0, sizeof(*stats));

    int result = validate_season(
        database,
        competition_id,
        season_id,
        season_year
    );

    if (result != SQLITE_OK) {
        return result;
    }

    int external_league_id = 0;

    result = resolve_competition_external_id(
        database,
        provider,
        competition_id,
        &external_league_id
    );

    if (result != SQLITE_OK) {
        return result;
    }

    char endpoint[128];

    int written = snprintf(
        endpoint,
        sizeof(endpoint),
        "/standings?league=%d&season=%d",
        external_league_id,
        season_year
    );

    if (written < 0 || (size_t)written >= sizeof(endpoint)) {
        return SQLITE_TOOBIG;
    }

    ApiResponse response;

    memset(&response, 0, sizeof(response));

    if (api_client_get(client, endpoint, &response) != 0) {
        api_response_free(&response);
        return SQLITE_ERROR;
    }

    if (response.http_status != 200 || response.body == NULL) {
        api_response_free(&response);
        return SQLITE_ERROR;
    }

    printf("\n========== RESPUESTA API-FOOTBALL ==========\n");

if (response.body != NULL) {
    printf("%s\n", response.body);
} else {
    printf("La API devolvió un cuerpo vacío.\n");
}

printf("============================================\n");

result = standing_sync_apply_json(
    database,
    provider,
    competition_id,
    season_id,
    response.body,
    stats
);

if (result != SQLITE_OK) {
    fprintf(stderr,
        "[StandingSync] Error procesando la respuesta. "
        "Código SQLite: %d\n",
        result
    );
}

    api_response_free(&response);

    return result;
}
