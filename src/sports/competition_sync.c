#include "sports/competition_sync.h"

#include <stdio.h>
#include <string.h>

#include "sports/competition_repository.h"
#include "database/provider_mapping_repository.h"
#include "api/api_parser.h"
#include "api/api_mappers.h"

/*
 * IDs internos de FutbolHub.
 *
 * Son las 19 competiciones seleccionadas:
 * España, Inglaterra, Italia, Francia, Alemania y UEFA.
 */
static const int selected_competition_ids[] = {
    12, 15, 16,       /* España */
    6, 10, 11,        /* Inglaterra */
    34, 37, 38,       /* Italia */
    39, 42, 43,       /* Francia */
    17, 20, 33,       /* Alemania */
    140, 141, 142, 143 /* UEFA */
};

#define SELECTED_COUNT \
    (sizeof(selected_competition_ids) / \
     sizeof(selected_competition_ids[0]))

static void copy_text(
    char *destination,
    size_t capacity,
    const char *source
)
{
    if (destination == NULL || capacity == 0) {
        return;
    }

    snprintf(
        destination,
        capacity,
        "%s",
        source != NULL ? source : ""
    );
}

int competition_sync_get_overview(
    Database *database,
    const char *provider,
    CompetitionSyncItem *items,
    size_t capacity,
    size_t *result_count
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        provider[0] == '\0' ||
        items == NULL ||
        result_count == NULL) {
        return SQLITE_MISUSE;
    }

    *result_count = 0;

    if (capacity < SELECTED_COUNT) {
        return SQLITE_TOOBIG;
    }

    for (size_t i = 0; i < SELECTED_COUNT; i++) {
        Competition competition = {0};

        int result = competition_repository_get_by_id(
            database,
            selected_competition_ids[i],
            &competition
        );

        if (result != SQLITE_OK) {
            fprintf(
                stderr,
                "[CompetitionSync] No se encontró la competición %d.\n",
                selected_competition_ids[i]
            );

            return result;
        }

        CompetitionSyncItem *item = &items[i];

        item->competition_id = competition.id;

        copy_text(
            item->competition_name,
            sizeof(item->competition_name),
            competition.name
        );

        item->is_mapped = 0;
        item->external_id[0] = '\0';

        ProviderMapping mapping = {0};

        result = provider_mapping_repository_get(
            database,
            provider,
            "competition",
            competition.id,
            &mapping
        );

        if (result == SQLITE_OK) {
            item->is_mapped = 1;

            copy_text(
                item->external_id,
                sizeof(item->external_id),
                mapping.external_id
            );
        } else if (result != SQLITE_NOTFOUND) {
            fprintf(
                stderr,
                "[CompetitionSync] Error consultando %s: %s\n",
                competition.name,
                sqlite3_errmsg(database_get_connection(database))
            );

            return result;
        }

        (*result_count)++;
    }

    return SQLITE_OK;
}


int competition_sync_apply_league_json(
    Database *database,
    const char *provider,
    int competition_id,
    const char *json
)
{
    if (database == NULL ||
        database_get_connection(database) == NULL ||
        provider == NULL ||
        provider[0] == '\0' ||
        competition_id <= 0 ||
        json == NULL ||
        json[0] == '\0') {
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

    ApiParsedResponse parsed = {0};

    if (api_parser_parse(json, &parsed) != 0) {
        fprintf(
            stderr,
            "[CompetitionSync] JSON inválido: %s\n",
            parsed.error
        );

        api_parser_cleanup(&parsed);
        return SQLITE_MISMATCH;
    }

    if (parsed.errors != NULL &&
        json_object_get_type(parsed.errors) == json_type_object &&
        json_object_object_length(parsed.errors) > 0) {
        api_parser_cleanup(&parsed);
        return SQLITE_ERROR;
    }

    if (parsed.response == NULL ||
        json_object_array_length(parsed.response) != 1) {
        api_parser_cleanup(&parsed);
        return SQLITE_NOTFOUND;
    }

    struct json_object *item =
        json_object_array_get_idx(parsed.response, 0);

    ApiLeague league = {0};

    if (api_mapper_read_league(item, &league) != 0) {
        api_parser_cleanup(&parsed);
        return SQLITE_MISMATCH;
    }

    char external_id[128];

    snprintf(
        external_id,
        sizeof(external_id),
        "%d",
        league.external_id
    );

    if (strcmp(mapping.external_id, external_id) != 0) {
        fprintf(
            stderr,
            "[CompetitionSync] ID externo incorrecto. "
            "Esperado: %s, recibido: %s\n",
            mapping.external_id,
            external_id
        );

        api_parser_cleanup(&parsed);
        return SQLITE_MISMATCH;
    }

    /*
     * Primero guarda las temporadas no actuales.
     * La actual se procesa al final para conservar
     * una única temporada actual.
     */
    for (size_t i = 0; i < league.season_count; i++) {
        ApiSeason *season = &league.seasons[i];

        if (season->is_current) {
            continue;
        }

        char season_name[16];

        snprintf(
            season_name,
            sizeof(season_name),
            "%d",
            season->year
        );

        result = competition_repository_add_season(
            database,
            competition_id,
            season_name,
            0
        );

        if (result != SQLITE_OK) {
            api_parser_cleanup(&parsed);
            return result;
        }
    }

    for (size_t i = 0; i < league.season_count; i++) {
        ApiSeason *season = &league.seasons[i];

        if (!season->is_current) {
            continue;
        }

        char season_name[16];

        snprintf(
            season_name,
            sizeof(season_name),
            "%d",
            season->year
        );

        result = competition_repository_add_season(
            database,
            competition_id,
            season_name,
            1
        );

        if (result != SQLITE_OK) {
            api_parser_cleanup(&parsed);
            return result;
        }
    }

    api_parser_cleanup(&parsed);

    return SQLITE_OK;
}


int competition_sync_refresh_one(
    Database *database,
    ApiClient *client,
    const char *provider,
    int competition_id
)
{
    if (database == NULL ||
        client == NULL ||
        !client->initialized ||
        provider == NULL ||
        provider[0] == '\0' ||
        competition_id <= 0) {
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
        fprintf(
            stderr,
            "[CompetitionSync] No existe mapeo para competición %d.\n",
            competition_id
        );
        return result;
    }

    char endpoint[192];

    int written = snprintf(
        endpoint,
        sizeof(endpoint),
        "/leagues?id=%s",
        mapping.external_id
    );

    if (written < 0 || (size_t)written >= sizeof(endpoint)) {
        return SQLITE_TOOBIG;
    }

    ApiResponse response = {0};

    if (api_client_get(client, endpoint, &response) != 0) {
        fprintf(
            stderr,
            "[CompetitionSync] Error HTTP: %s\n",
            response.error
        );

        api_response_free(&response);
        return SQLITE_IOERR;
    }

    if (response.http_status != 200) {
        fprintf(
            stderr,
            "[CompetitionSync] HTTP status: %ld\n",
            response.http_status
        );

        api_response_free(&response);
        return SQLITE_ERROR;
    }

    result = competition_sync_apply_league_json(
        database,
        provider,
        competition_id,
        response.body
    );

    api_response_free(&response);

    if (result == SQLITE_OK) {
        printf(
            "[CompetitionSync] Sincronizada competición interna %d.\n",
            competition_id
        );
    }

    return result;
}



int competition_sync_refresh_all(
    Database *database,
    ApiClient *client,
    const char *provider,
    size_t max_requests,
    CompetitionSyncStats *stats
)
{
    if (database == NULL ||
        client == NULL ||
        provider == NULL ||
        provider[0] == '\0' ||
        stats == NULL ||
        !client->initialized ||
        max_requests == 0) {
        return SQLITE_MISUSE;
    }

    memset(stats, 0, sizeof(*stats));

    CompetitionSyncItem items[COMPETITION_SYNC_TARGET_COUNT];

    size_t count = 0;

    int result = competition_sync_get_overview(
        database,
        provider,
        items,
        COMPETITION_SYNC_TARGET_COUNT,
        &count
    );

    if (result != SQLITE_OK) {
        return result;
    }

    stats->total = count;

    for (size_t i = 0; i < count; i++) {
        if (items[i].is_mapped) {
            stats->mapped++;
        }
    }

    for (size_t i = 0; i < count; i++) {
        if (!items[i].is_mapped) {
            stats->skipped++;
            continue;
        }

        if (stats->attempted >= max_requests) {
            stats->skipped++;
            continue;
        }

        stats->attempted++;

        printf(
            "[CompetitionSync] (%zu/%zu) Sincronizando %s...\n",
            stats->attempted,
            max_requests,
            items[i].competition_name
        );

        result = competition_sync_refresh_one(
            database,
            client,
            provider,
            items[i].competition_id
        );

        if (result == SQLITE_OK) {
            stats->succeeded++;
        } else {
            stats->failed++;

            fprintf(
                stderr,
                "[CompetitionSync] Falló %s. Código: %d\n",
                items[i].competition_name,
                result
            );
        }
    }

    printf("\n========== RESUMEN DE SINCRONIZACIÓN ==========\n");
    printf("Competiciones seleccionadas: %zu\n", stats->total);
    printf("Competiciones vinculadas:    %zu\n", stats->mapped);
    printf("Peticiones realizadas:       %zu\n", stats->attempted);
    printf("Sincronizaciones correctas:  %zu\n", stats->succeeded);
    printf("Sincronizaciones fallidas:   %zu\n", stats->failed);
    printf("Competiciones omitidas:      %zu\n", stats->skipped);
    printf("===============================================\n");

    return SQLITE_OK;
}
