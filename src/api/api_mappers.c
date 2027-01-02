#include "api/api_mappers.h"

#include <stdio.h>
#include <string.h>

static int copy_json_string(
    struct json_object *object,
    const char *key,
    char *destination,
    size_t capacity,
    int required
)
{
    struct json_object *value = NULL;

    if (object == NULL ||
        destination == NULL ||
        capacity == 0) {
        return -1;
    }

    destination[0] = '\0';

    if (!json_object_object_get_ex(object, key, &value) ||
        value == NULL ||
        !json_object_is_type(value, json_type_string)) {
        return required ? -1 : 0;
    }

    const char *source = json_object_get_string(value);

    if (source == NULL) {
        return required ? -1 : 0;
    }

    snprintf(destination, capacity, "%s", source);

    return 0;
}

static int read_positive_integer(
    struct json_object *object,
    const char *key,
    int *destination,
    int required
)
{
    struct json_object *value = NULL;

    if (object == NULL || destination == NULL) {
        return -1;
    }

    *destination = 0;

    if (!json_object_object_get_ex(object, key, &value) ||
        value == NULL ||
        !json_object_is_type(value, json_type_int)) {
        return required ? -1 : 0;
    }

    int number = json_object_get_int(value);

    if (number <= 0) {
        return required ? -1 : 0;
    }

    *destination = number;

    return 0;
}

static int read_boolean(
    struct json_object *object,
    const char *key
)
{
    struct json_object *value = NULL;

    if (!json_object_object_get_ex(object, key, &value) ||
        value == NULL) {
        return 0;
    }

    if (json_object_is_type(value, json_type_boolean)) {
        return json_object_get_boolean(value) ? 1 : 0;
    }

    return 0;
}

static int read_seasons(
    struct json_object *item,
    ApiLeague *league
)
{
    struct json_object *seasons = NULL;

    if (!json_object_object_get_ex(item, "seasons", &seasons) ||
        seasons == NULL ||
        !json_object_is_type(seasons, json_type_array)) {
        return 0;
    }

    size_t total = json_object_array_length(seasons);

    for (size_t i = 0;
         i < total && league->season_count < API_MAPPER_MAX_SEASONS;
         i++) {

        struct json_object *season =
            json_object_array_get_idx(seasons, i);

        if (season == NULL ||
            !json_object_is_type(season, json_type_object)) {
            continue;
        }

        int year = 0;

        if (read_positive_integer(
                season,
                "year",
                &year,
                1
            ) != 0) {
            continue;
        }

        ApiSeason *result =
            &league->seasons[league->season_count];

        result->year = year;
        result->is_current = read_boolean(season, "current");

        if (result->is_current) {
            league->current_season = year;
        }

        league->season_count++;
    }

    return 0;
}

int api_mapper_read_league(
    struct json_object *item,
    ApiLeague *league
)
{
    if (item == NULL || league == NULL ||
        !json_object_is_type(item, json_type_object)) {
        return -1;
    }

    memset(league, 0, sizeof(*league));

    struct json_object *league_object = NULL;
    struct json_object *country_object = NULL;

    if (!json_object_object_get_ex(
            item, "league", &league_object) ||
        league_object == NULL ||
        !json_object_is_type(league_object, json_type_object)) {
        return -1;
    }

    if (read_positive_integer(
            league_object,
            "id",
            &league->external_id,
            1
        ) != 0) {
        return -1;
    }

    if (copy_json_string(
            league_object,
            "name",
            league->name,
            sizeof(league->name),
            1
        ) != 0) {
        return -1;
    }

    copy_json_string(
        league_object,
        "type",
        league->type,
        sizeof(league->type),
        0
    );

    if (json_object_object_get_ex(
            item, "country", &country_object) &&
        country_object != NULL &&
        json_object_is_type(country_object, json_type_object)) {

        copy_json_string(
            country_object,
            "name",
            league->country_name,
            sizeof(league->country_name),
            0
        );

        copy_json_string(
            country_object,
            "code",
            league->country_code,
            sizeof(league->country_code),
            0
        );
    }

    read_seasons(item, league);

    return 0;
}

int api_mapper_read_team(
    struct json_object *item,
    ApiTeam *team
)
{
    if (item == NULL || team == NULL ||
        !json_object_is_type(item, json_type_object)) {
        return -1;
    }

    memset(team, 0, sizeof(*team));

    struct json_object *team_object = NULL;

    if (!json_object_object_get_ex(
            item,
            "team",
            &team_object
        ) ||
        team_object == NULL ||
        !json_object_is_type(team_object, json_type_object)) {
        return -1;
    }

    if (read_positive_integer(
            team_object,
            "id",
            &team->external_id,
            1
        ) != 0) {
        return -1;
    }

    if (copy_json_string(
            team_object,
            "name",
            team->name,
            sizeof(team->name),
            1
        ) != 0) {
        return -1;
    }

    copy_json_string(
        team_object,
        "code",
        team->code,
        sizeof(team->code),
        0
    );

    copy_json_string(
        team_object,
        "country",
        team->country_name,
        sizeof(team->country_name),
        0
    );

    copy_json_string(
        team_object,
        "logo",
        team->logo_url,
        sizeof(team->logo_url),
        0
    );

    read_positive_integer(
        team_object,
        "founded",
        &team->founded,
        0
    );

    return 0;
}