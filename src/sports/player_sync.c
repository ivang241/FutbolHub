
#include "sports/player_sync.h"

#include "sports/player.h"
#include "sports/player_repository.h"

#include "database/provider_mapping_repository.h"

#include "api/api_parser.h"
#include "api/api_mappers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

static int resolve_nationality_code(
    Database *database,
    const char *nationality,
    char *country_code,
    size_t capacity
)
{
    if (database == NULL ||
        nationality == NULL ||
        country_code == NULL ||
        capacity == 0) {
        return SQLITE_MISUSE;
    }

    country_code[0] = '\0';

    if (nationality[0] == '\0') {
        return SQLITE_OK;
    }

    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT code FROM countries "
        "WHERE name = ?1 COLLATE NOCASE "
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

    sqlite3_bind_text(
        statement,
        1,
        nationality,
        -1,
        SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        const unsigned char *code =
            sqlite3_column_text(statement, 0);

        if (code != NULL) {
            snprintf(
                country_code,
                capacity,
                "%s",
                (const char *)code
            );
        }

        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        /* Nacionalidad no incluida en countries. */
        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);

    return result;
}

static int verify_team_season(
    Database *database,
    int team_id,
    int season_id
)
{
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT 1 "
        "FROM competition_teams "
        "WHERE team_id = ?1 "
        "AND season_id = ?2 "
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

    sqlite3_bind_int(statement, 1, team_id);
    sqlite3_bind_int(statement, 2, season_id);

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        result = SQLITE_NOTFOUND;
    }

    sqlite3_finalize(statement);

    return result;
}

static int link_player(
    Database *database,
    int team_id,
    int player_id,
    int season_id,
    int shirt_number,
    const char *position
)
{
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "INSERT INTO team_players "
        "(team_id, player_id, season_id, shirt_number, position) "
        "VALUES (?1, ?2, ?3, ?4, ?5) "
        "ON CONFLICT(team_id, player_id, season_id) "
        "DO UPDATE SET "
        "shirt_number = excluded.shirt_number, "
        "position = excluded.position;";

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

    sqlite3_bind_int(statement, 1, team_id);
    sqlite3_bind_int(statement, 2, player_id);
    sqlite3_bind_int(statement, 3, season_id);

    if (shirt_number > 0) {
        sqlite3_bind_int(statement, 4, shirt_number);
    } else {
        sqlite3_bind_null(statement, 4);
    }

    sqlite3_bind_text(
        statement,
        5,
        position != NULL ? position : "",
        -1,
        SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);

    return result;
}

static int read_shirt_number(
    struct json_object *item,
    int *shirt_number
)
{
    if (item == NULL || shirt_number == NULL) {
        return SQLITE_MISUSE;
    }

    *shirt_number = 0;

    struct json_object *value = NULL;

    if (!json_object_object_get_ex(
            item,
            "number",
            &value
        ) ||
        value == NULL ||
        json_object_is_type(value, json_type_null)) {
        return SQLITE_OK;
    }

    if (!json_object_is_type(value, json_type_int)) {
        return SQLITE_MISMATCH;
    }

    int number = json_object_get_int(value);

    if (number < 0 || number > 999) {
        return SQLITE_CONSTRAINT;
    }

    *shirt_number = number;

    return SQLITE_OK;
}

int player_sync_apply_json(
    Database *database,
    const char *provider,
    int team_id,
    int season_id,
    const char *json,
    PlayerSyncStats *stats
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        provider[0] == '\0' ||
        team_id <= 0 ||
        season_id <= 0 ||
        json == NULL ||
        stats == NULL) {
        return SQLITE_MISUSE;
    }

    memset(stats, 0, sizeof(*stats));

    int result = database_execute(database, "BEGIN IMMEDIATE;");

    if (result != SQLITE_OK) {
        return result;
    }

    result = verify_team_season(
        database,
        team_id,
        season_id
    );

    if (result != SQLITE_OK) {
        database_execute(database, "ROLLBACK;");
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
        !json_object_is_type(parsed.response, json_type_array) ||
        json_object_array_length(parsed.response) != 1) {
        api_parser_cleanup(&parsed);
        database_execute(database, "ROLLBACK;");
        return SQLITE_MISMATCH;
    }

    struct json_object *team_response =
        json_object_array_get_idx(parsed.response, 0);

    struct json_object *players = NULL;

    if (team_response == NULL ||
        !json_object_is_type(team_response, json_type_object) ||
        !json_object_object_get_ex(
            team_response,
            "players",
            &players
        ) ||
        players == NULL ||
        !json_object_is_type(players, json_type_array)) {

        api_parser_cleanup(&parsed);
        database_execute(database, "ROLLBACK;");
        return SQLITE_MISMATCH;
    }

    size_t total = json_object_array_length(players);

    for (size_t i = 0; i < total; i++) {
        struct json_object *item =
            json_object_array_get_idx(players, i);

        ApiPlayer api_player = {0};

        if (api_mapper_read_player(item, &api_player) != 0) {
            result = SQLITE_MISMATCH;
            stats->failed++;
            break;
        }

        int shirt_number = 0;

        result = read_shirt_number(item, &shirt_number);

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        stats->received++;

        Player player = {0};

        snprintf(
            player.name,
            sizeof(player.name),
            "%s",
            api_player.name
        );

        snprintf(
            player.first_name,
            sizeof(player.first_name),
            "%s",
            api_player.first_name
        );

        snprintf(
            player.last_name,
            sizeof(player.last_name),
            "%s",
            api_player.last_name
        );

        snprintf(
            player.date_of_birth,
            sizeof(player.date_of_birth),
            "%s",
            api_player.date_of_birth
        );

        snprintf(
            player.position,
            sizeof(player.position),
            "%s",
            api_player.position
        );

        snprintf(
            player.photo_url,
            sizeof(player.photo_url),
            "%s",
            api_player.photo_url
        );

        result = resolve_nationality_code(
            database,
            api_player.nationality,
            player.nationality_code,
            sizeof(player.nationality_code)
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        char external_id[32];

        snprintf(
            external_id,
            sizeof(external_id),
            "%d",
            api_player.external_id
        );

        ProviderMapping mapping = {0};

        result = provider_mapping_repository_get_by_external_id(
            database,
            provider,
            "player",
            external_id,
            &mapping
        );

        int player_id = 0;

        if (result == SQLITE_OK) {
            player.id = mapping.entity_id;

            result = player_repository_update(
                database,
                &player
            );

            if (result == SQLITE_OK) {
                stats->updated++;
                player_id = player.id;
            }
        } else if (result == SQLITE_NOTFOUND) {

            result = player_repository_create(
                database,
                &player,
                &player_id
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
                    "player"
                );

                new_mapping.entity_id = player_id;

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

        result = link_player(
            database,
            team_id,
            player_id,
            season_id,
            shirt_number,
            api_player.position
        );

        if (result != SQLITE_OK) {
            stats->failed++;
            break;
        }

        stats->linked++;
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

int player_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int team_id,
    int season_id,
    PlayerSyncStats *stats
)
{
    if (database == NULL ||
        client == NULL ||
        !client->initialized ||
        provider == NULL ||
        team_id <= 0 ||
        season_id <= 0 ||
        stats == NULL) {
        return SQLITE_MISUSE;
    }

    int result = verify_team_season(
        database,
        team_id,
        season_id
    );

    if (result != SQLITE_OK) {
        return result;
    }

    ProviderMapping mapping = {0};

    result = provider_mapping_repository_get(
        database,
        provider,
        "team",
        team_id,
        &mapping
    );

    if (result != SQLITE_OK) {
        return result;
    }

    char endpoint[192];

    snprintf(
        endpoint,
        sizeof(endpoint),
        "/players/squads?team=%s",
        mapping.external_id
    );

    ApiResponse response = {0};

    result = api_client_get(
        client,
        endpoint,
        &response
    );

    if (result != 0) {
        api_response_free(&response);
        return SQLITE_IOERR;
    }

    if (response.http_status != 200 || response.body == NULL) {
        api_response_free(&response);
        return SQLITE_ERROR;
    }

    result = player_sync_apply_json(
        database,
        provider,
        team_id,
        season_id,
        response.body,
        stats
    );

    api_response_free(&response);

    return result;
}
