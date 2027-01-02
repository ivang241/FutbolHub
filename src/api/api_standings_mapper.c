
#include "api/api_standings_mapper.h"

#include <string.h>
#include <stdio.h>

static int read_integer(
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

    *destination = json_object_get_int(value);

    return required && *destination < 0 ? -1 : 0;
}

static int read_string(
    struct json_object *object,
    const char *key,
    char *destination,
    size_t capacity,
    int required
)
{
    struct json_object *value = NULL;

    if (object == NULL || destination == NULL || capacity == 0) {
        return -1;
    }

    destination[0] = '\0';

    if (!json_object_object_get_ex(object, key, &value) ||
        value == NULL ||
        !json_object_is_type(value, json_type_string)) {
        return required ? -1 : 0;
    }

    const char *source = json_object_get_string(value);

    if (source == NULL || source[0] == '\0') {
        return required ? -1 : 0;
    }

    snprintf(destination, capacity, "%s", source);

    return 0;
}

static int read_team(
    struct json_object *item,
    ApiStanding *standing
)
{
    struct json_object *team = NULL;

    if (!json_object_object_get_ex(item, "team", &team) ||
        team == NULL ||
        !json_object_is_type(team, json_type_object)) {
        return -1;
    }

    if (read_integer(
            team,
            "id",
            &standing->external_team_id,
            1
        ) != 0) {
        return -1;
    }

    if (read_string(
            team,
            "name",
            standing->team_name,
            sizeof(standing->team_name),
            1
        ) != 0) {
        return -1;
    }

    read_string(
        team,
        "logo",
        standing->logo_url,
        sizeof(standing->logo_url),
        0
    );

    return 0;
}

static int read_statistics(
    struct json_object *item,
    ApiStanding *standing
)
{
    struct json_object *all = NULL;
    struct json_object *goals = NULL;

    if (!json_object_object_get_ex(item, "all", &all) ||
        all == NULL ||
        !json_object_is_type(all, json_type_object)) {
        return -1;
    }

    if (read_integer(all, "played", &standing->played, 1) != 0 ||
        read_integer(all, "win", &standing->won, 1) != 0 ||
        read_integer(all, "draw", &standing->drawn, 1) != 0 ||
        read_integer(all, "lose", &standing->lost, 1) != 0) {
        return -1;
    }

    if (!json_object_object_get_ex(all, "goals", &goals) ||
        goals == NULL ||
        !json_object_is_type(goals, json_type_object)) {
        return -1;
    }

    if (read_integer(
            goals, "for", &standing->goals_for, 1
        ) != 0 ||
        read_integer(
            goals, "against", &standing->goals_against, 1
        ) != 0) {
        return -1;
    }

    if (standing->won + standing->drawn + standing->lost !=
        standing->played) {
        return -1;
    }

    standing->goal_difference =
        standing->goals_for - standing->goals_against;

    return 0;
}

static int read_row(
    struct json_object *item,
    ApiStanding *standing
)
{
    if (item == NULL ||
        !json_object_is_type(item, json_type_object)) {
        return -1;
    }

    memset(standing, 0, sizeof(*standing));

    if (read_integer(item, "rank", &standing->position, 1) != 0 ||
        standing->position <= 0) {
        return -1;
    }

    if (read_integer(item, "points", &standing->points, 1) != 0) {
        return -1;
    }

    int api_goal_difference = 0;

    if (read_integer(
            item,
            "goalsDiff",
            &api_goal_difference,
            1
        ) != 0) {
        return -1;
    }

    if (read_team(item, standing) != 0 ||
        read_statistics(item, standing) != 0) {
        return -1;
    }

    if (standing->goal_difference != api_goal_difference) {
        return -1;
    }

    return 0;
}

int api_standings_mapper_read(
    struct json_object *item,
    ApiStandings *result
)
{
    if (item == NULL || result == NULL ||
        !json_object_is_type(item, json_type_object)) {
        return -1;
    }

    memset(result, 0, sizeof(*result));

    struct json_object *league = NULL;
    struct json_object *standings_groups = NULL;

    if (!json_object_object_get_ex(item, "league", &league) ||
        league == NULL ||
        !json_object_is_type(league, json_type_object)) {
        return -1;
    }

    if (read_integer(
            league,
            "id",
            &result->external_league_id,
            1
        ) != 0 ||
        read_integer(
            league,
            "season",
            &result->season_year,
            1
        ) != 0) {
        return -1;
    }

    if (!json_object_object_get_ex(
            league,
            "standings",
            &standings_groups
        ) ||
        standings_groups == NULL ||
        !json_object_is_type(standings_groups, json_type_array)) {
        return -1;
    }

    size_t group_count =
        json_object_array_length(standings_groups);

    if (group_count == 0 ||
        group_count > API_STANDINGS_MAX_GROUPS) {
        return -1;
    }

    for (size_t group = 0; group < group_count; group++) {
        struct json_object *rows =
            json_object_array_get_idx(standings_groups, group);

        if (rows == NULL ||
            !json_object_is_type(rows, json_type_array)) {
            return -1;
        }

        size_t row_count = json_object_array_length(rows);

        for (size_t i = 0; i < row_count; i++) {
            if (result->standing_count >= API_STANDINGS_MAX_TEAMS) {
                return -1;
            }

            struct json_object *row =
                json_object_array_get_idx(rows, i);

            ApiStanding *standing =
                &result->standings[result->standing_count];

            if (read_row(row, standing) != 0) {
                return -1;
            }

            result->standing_count++;
        }
    }

    return result->standing_count > 0 ? 0 : -1;
}
