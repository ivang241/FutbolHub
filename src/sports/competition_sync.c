#include "sports/competition_sync.h"

#include <stdio.h>
#include <string.h>

#include "sports/competition_repository.h"
#include "database/provider_mapping_repository.h"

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