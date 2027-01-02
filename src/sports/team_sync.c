
#include "sports/team_sync.h"

#include "sports/team.h"
#include "sports/team_repository.h"
#include "sports/competition_repository.h"
#include "database/provider_mapping_repository.h"
#include "api/api_parser.h"
#include "api/api_mappers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int resolve_country_code(
    Database *database,
    const char *country_name,
    char *code,
    size_t capacity
)
{
    if (country_name == NULL || country_name[0] == '\0') {
        code[0] = '\0';
        return SQLITE_OK;
    }

    sqlite3_stmt *statement = NULL;

    const char *sql =
        "SELECT code FROM countries "
        "WHERE name = ?1 COLLATE NOCASE LIMIT 1;";

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql, -1, &statement, NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_text(
        statement, 1, country_name, -1, SQLITE_TRANSIENT
    );

    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        snprintf(
            code,
            capacity,
            "%s",
            sqlite3_column_text(statement, 0)
        );
        result = SQLITE_OK;
    } else if (result == SQLITE_DONE) {
        code[0] = '\0';
        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);
    return result;
}

static int link_team(
    Database *database,
    int competition_id,
    int season_id,
    int team_id
)
{
    sqlite3_stmt *statement = NULL;

    const char *sql =
        "INSERT INTO competition_teams "
        "(competition_id, season_id, team_id) "
        "VALUES (?1, ?2, ?3) "
        "ON CONFLICT(season_id, team_id) DO NOTHING;";

    int result = sqlite3_prepare_v2(
        database_get_connection(database),
        sql, -1, &statement, NULL
    );

    if (result != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(statement, 1, competition_id);
    sqlite3_bind_int(statement, 2, season_id);
    sqlite3_bind_int(statement, 3, team_id);

    result = sqlite3_step(statement);

    if (result == SQLITE_DONE) {
        result = SQLITE_OK;
    }

    sqlite3_finalize(statement);
    return result;
}

int team_sync_apply_json(
    Database *database,
    const char *provider,
    int competition_id,
    int season_id,
    const char *json,
    TeamSyncStats *stats
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL || provider[0] == '\0' ||
        competition_id <= 0 || season_id <= 0 ||
        json == NULL || json[0] == '\0' ||
        stats == NULL) {
        return SQLITE_MISUSE;
    }

    memset(stats, 0, sizeof(*stats));

    sqlite3 *connection = database_get_connection(database);

    int result = database_execute(database, "BEGIN IMMEDIATE;");

    if (result != SQLITE_OK) {
        return result;
    }

    ProviderMapping competition_mapping = {0};

    result = provider_mapping_repository_get(
        database, provider, "competition",
        competition_id, &competition_mapping
    );

    if (result != SQLITE_OK) {
        database_execute(database, "ROLLBACK;");
        return result;
    }

    sqlite3_stmt *season_statement = NULL;

    result = sqlite3_prepare_v2(
        connection,
        "SELECT 1 FROM seasons "
        "WHERE id = ?1 AND competition_id = ?2;",
        -1, &season_statement, NULL
    );

    if (result != SQLITE_OK) {
        database_execute(database, "ROLLBACK;");
        return result;
    }

    sqlite3_bind_int(season_statement, 1, season_id);
    sqlite3_bind_int(season_statement, 2, competition_id);

    result = sqlite3_step(season_statement);
    sqlite3_finalize(season_statement);

    if (result != SQLITE_ROW) {
        database_execute(database, "ROLLBACK;");
        return SQLITE_NOTFOUND;
    }

    ApiParsedResponse parsed = {0};

    if (api_parser_parse(json, &parsed) != 0) {
        api_parser_cleanup(&parsed);
        database_execute(database, "ROLLBACK;");
        return SQLITE_MISMATCH;
    }

    if (parsed.errors != NULL &&
    json_object_is_type(parsed.errors, json_type_object) &&
    json_object_object_length(parsed.errors) > 0) {

    fprintf(
        stderr,
        "\n[TeamSync] API-Football devolvió errores:\n%s\n",
        json_object_to_json_string_ext(
            parsed.errors,
            JSON_C_TO_STRING_PRETTY
        )
    );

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

    size_t count = json_object_array_length(parsed.response);
    stats->received = count;

    for (size_t i = 0; i < count; i++) {
        struct json_object *item =
            json_object_array_get_idx(parsed.response, i);

        ApiTeam api_team = {0};

        if (api_mapper_read_team(item, &api_team) != 0) {
            result = SQLITE_MISMATCH;
            break;
        }

        char external_id[128];

        snprintf(
            external_id, sizeof(external_id),
            "%d", api_team.external_id
        );

        ProviderMapping mapping = {0};

        int lookup = provider_mapping_repository_get_by_external_id(
            database, provider, "team", external_id, &mapping
        );

        if (lookup != SQLITE_OK && lookup != SQLITE_NOTFOUND) {
            result = lookup;
            break;
        }

        Team team = {0};

        snprintf(team.name, sizeof(team.name), "%s", api_team.name);
        snprintf(team.code, sizeof(team.code), "%s", api_team.code);
        snprintf(team.logo_url, sizeof(team.logo_url), "%s",
                 api_team.logo_url);
        team.founded = api_team.founded;

        result = resolve_country_code(
            database,
            api_team.country_name,
            team.country_code,
            sizeof(team.country_code)
        );

        if (result != SQLITE_OK) {
            break;
        }

        int team_id = 0;

        if (lookup == SQLITE_OK) {
            team.id = mapping.entity_id;

            result = team_repository_update(database, &team);

            if (result == SQLITE_OK) {
                stats->updated++;
            }
        } else {
            result = team_repository_create(
                database, &team, &team_id
            );

            if (result == SQLITE_OK) {
                stats->created++;
            }
        }

        if (result != SQLITE_OK) {
            break;
        }

        if (lookup == SQLITE_OK) {
            team_id = mapping.entity_id;
        }

        if (lookup == SQLITE_NOTFOUND) {
            ProviderMapping new_mapping = {0};

            snprintf(
                new_mapping.provider,
                sizeof(new_mapping.provider), "%s", provider
            );

            snprintf(
                new_mapping.entity_type,
                sizeof(new_mapping.entity_type), "team"
            );

            new_mapping.entity_id = team_id;

            snprintf(
                new_mapping.external_id,
                sizeof(new_mapping.external_id), "%s", external_id
            );

            result = provider_mapping_repository_save(
                database, &new_mapping
            );

            if (result != SQLITE_OK) {
                break;
            }
        }

        result = link_team(
            database, competition_id, season_id, team_id
        );

        if (result != SQLITE_OK) {
            break;
        }

        stats->linked++;
    }

    api_parser_cleanup(&parsed);

    if (result == SQLITE_OK) {
        result = database_execute(database, "COMMIT;");
    } else {
        database_execute(database, "ROLLBACK;");
    }

    if (result != SQLITE_OK) {
        database_execute(database, "ROLLBACK;");
    }

    return result;
}


int team_sync_refresh(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id,
    int season_id,
    int season_year,
    TeamSyncStats *stats
)
{
    if (database == NULL || client == NULL ||
        !client->initialized || provider == NULL ||
        competition_id <= 0 || season_id <= 0 ||
        season_year <= 0 || stats == NULL) {
        fprintf(stderr, "[TeamSync] Parámetros no válidos.\n");
        return SQLITE_MISUSE;
    }

    ProviderMapping mapping = {0};

    int result = provider_mapping_repository_get(
        database, provider, "competition",
        competition_id, &mapping
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[TeamSync] Error obteniendo mapeo: %d\n",
            result
        );
        return result;
    }

    fprintf(
        stdout,
        "[TeamSync] Mapeo encontrado: competición %d -> API %s\n",
        competition_id,
        mapping.external_id
    );

    char endpoint[192];

    int length = snprintf(
        endpoint, sizeof(endpoint),
        "/teams?league=%s&season=%d",
        mapping.external_id, season_year
    );

    if (length < 0 || (size_t)length >= sizeof(endpoint)) {
        fprintf(stderr, "[TeamSync] Endpoint demasiado largo.\n");
        return SQLITE_TOOBIG;
    }

    fprintf(stdout, "[TeamSync] Consultando: %s\n", endpoint);

    ApiResponse response = {0};

    int api_result = api_client_get(client, endpoint, &response);

    if (api_result != 0) {
        fprintf(
            stderr,
            "[TeamSync] Error de transporte: %d\n",
            api_result
        );

        if (response.error[0] != '\0') {
            fprintf(stderr, "[TeamSync] Detalle: %s\n", response.error);
        }

        api_response_free(&response);
        return SQLITE_IOERR;
    }

    fprintf(
        stdout,
        "[TeamSync] HTTP status: %ld\n",
        response.http_status
    );

    if (response.http_status != 200) {
        fprintf(
            stderr,
            "[TeamSync] Respuesta HTTP no válida.\n"
        );

        if (response.body != NULL) {
            fprintf(stderr, "[TeamSync] Respuesta API: %.2000s\n",
                    response.body);
        }

        api_response_free(&response);
        return SQLITE_ERROR;
    }

    result = team_sync_apply_json(
        database,
        provider,
        competition_id,
        season_id,
        response.body,
        stats
    );

    if (result != SQLITE_OK) {
        fprintf(
            stderr,
            "[TeamSync] Error procesando JSON o guardando equipos: %d\n",
            result
        );
    }

    api_response_free(&response);

    return result;
}

