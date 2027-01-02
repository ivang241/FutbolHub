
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



int api_mapper_read_player(
    struct json_object *item,
    ApiPlayer *player
)
{
    if (item == NULL ||
        player == NULL ||
        !json_object_is_type(item, json_type_object)) {
        return -1;
    }

    memset(player, 0, sizeof(*player));

        struct json_object *player_object = NULL;

    /*
     * /players/squads entrega el jugador directamente.
     * Otros endpoints pueden entregarlo dentro de "player".
     */
    if (json_object_object_get_ex(
            item,
            "player",
            &player_object
        )) {

        if (player_object == NULL ||
            !json_object_is_type(
                player_object,
                json_type_object
            )) {
            return -1;
        }

    } else {
        player_object = item;
    }

    if (read_positive_integer(
            player_object,
            "id",
            &player->external_id,
            1
        ) != 0) {
        return -1;
    }

    if (copy_json_string(
            player_object,
            "name",
            player->name,
            sizeof(player->name),
            1
        ) != 0) {
        return -1;
    }

    copy_json_string(
        player_object,
        "firstname",
        player->first_name,
        sizeof(player->first_name),
        0
    );

    copy_json_string(
        player_object,
        "lastname",
        player->last_name,
        sizeof(player->last_name),
        0
    );

    copy_json_string(
        player_object,
        "nationality",
        player->nationality,
        sizeof(player->nationality),
        0
    );

    copy_json_string(
        player_object,
        "photo",
        player->photo_url,
        sizeof(player->photo_url),
        0
    );

    /* Fecha de nacimiento */
    struct json_object *birth_object = NULL;

    if (json_object_object_get_ex(
            player_object,
            "birth",
            &birth_object
        ) &&
        birth_object != NULL &&
        json_object_is_type(birth_object, json_type_object)) {

        copy_json_string(
            birth_object,
            "date",
            player->date_of_birth,
            sizeof(player->date_of_birth),
            0
        );
    }

    /* Posición directa, si existe */
    copy_json_string(
        player_object,
        "position",
        player->position,
        sizeof(player->position),
        0
    );

    /* Alternativa: statistics[].games.position */
    if (player->position[0] == '\0') {

        struct json_object *statistics = NULL;

        if (json_object_object_get_ex(
                item,
                "statistics",
                &statistics
            ) &&
            statistics != NULL &&
            json_object_is_type(statistics, json_type_array) &&
            json_object_array_length(statistics) > 0) {

            struct json_object *first_statistics =
                json_object_array_get_idx(statistics, 0);

            struct json_object *games = NULL;

            if (first_statistics != NULL &&
                json_object_is_type(
                    first_statistics,
                    json_type_object
                ) &&
                json_object_object_get_ex(
                    first_statistics,
                    "games",
                    &games
                ) &&
                games != NULL &&
                json_object_is_type(games, json_type_object)) {

                copy_json_string(
                    games,
                    "position",
                    player->position,
                    sizeof(player->position),
                    0
                );
            }
        }
    }

    return 0;
}

static int read_optional_integer(
    struct json_object *object,
    const char *key,
    int *destination
)
{
    struct json_object *value = NULL;

    *destination = 0;

    if (!json_object_object_get_ex(object, key, &value) ||
        value == NULL ||
        json_object_is_type(value, json_type_null)) {
        return 0;
    }

    if (!json_object_is_type(value, json_type_int)) {
        return -1;
    }

    *destination = json_object_get_int(value);
    return 0;
}

int api_mapper_read_match(
    struct json_object *item,
    ApiMatch *match
)
{
    if (item == NULL ||
        match == NULL ||
        !json_object_is_type(item, json_type_object)) {
        return -1;
    }

    memset(match, 0, sizeof(*match));

    struct json_object *fixture = NULL;
    struct json_object *league = NULL;
    struct json_object *teams = NULL;
    struct json_object *goals = NULL;
    struct json_object *home = NULL;
    struct json_object *away = NULL;
    struct json_object *status = NULL;
    struct json_object *venue = NULL;

    if (!json_object_object_get_ex(item, "fixture", &fixture) ||
        fixture == NULL ||
        !json_object_is_type(fixture, json_type_object)) {
        return -1;
    }

    if (read_positive_integer(
            fixture, "id", &match->external_id, 1
        ) != 0) {
        return -1;
    }

    if (copy_json_string(
            fixture, "date",
            match->start_time,
            sizeof(match->start_time),
            1
        ) != 0) {
        return -1;
    }

    if (strlen(match->start_time) < 10) {
        return -1;
    }

    memcpy(match->match_date, match->start_time, 10);
    match->match_date[10] = '\0';

    if (!json_object_object_get_ex(item, "league", &league) ||
        league == NULL ||
        !json_object_is_type(league, json_type_object)) {
        return -1;
    }

    if (read_positive_integer(
            league, "id",
            &match->competition_external_id, 1
        ) != 0) {
        return -1;
    }

    if (read_positive_integer(
            league, "season",
            &match->season_year, 1
        ) != 0) {
        return -1;
    }

    if (!json_object_object_get_ex(item, "teams", &teams) ||
        teams == NULL ||
        !json_object_is_type(teams, json_type_object)) {
        return -1;
    }

    if (!json_object_object_get_ex(teams, "home", &home) ||
        home == NULL ||
        !json_object_is_type(home, json_type_object)) {
        return -1;
    }

    if (!json_object_object_get_ex(teams, "away", &away) ||
        away == NULL ||
        !json_object_is_type(away, json_type_object)) {
        return -1;
    }

    if (read_positive_integer(
            home, "id",
            &match->home_team_external_id, 1
        ) != 0 ||
        read_positive_integer(
            away, "id",
            &match->away_team_external_id, 1
        ) != 0) {
        return -1;
    }

    if (match->home_team_external_id ==
        match->away_team_external_id) {
        return -1;
    }

    if (!json_object_object_get_ex(
            fixture, "status", &status
        ) ||
        status == NULL ||
        !json_object_is_type(status, json_type_object)) {
        return -1;
    }

    if (copy_json_string(
            status, "short",
            match->status,
            sizeof(match->status),
            1
        ) != 0) {
        return -1;
    }

    if (json_object_object_get_ex(
            fixture, "venue", &venue
        ) &&
        venue != NULL &&
        json_object_is_type(venue, json_type_object)) {

        copy_json_string(
            venue, "name",
            match->venue,
            sizeof(match->venue),
            0
        );
    }

    if (json_object_object_get_ex(item, "goals", &goals) &&
        goals != NULL &&
        json_object_is_type(goals, json_type_object)) {

        if (read_optional_integer(
                goals, "home", &match->home_score
            ) != 0 ||
            read_optional_integer(
                goals, "away", &match->away_score
            ) != 0) {
            return -1;
        }

        struct json_object *home_score = NULL;
        struct json_object *away_score = NULL;

        int has_home = json_object_object_get_ex(
            goals, "home", &home_score
        ) && home_score != NULL &&
            !json_object_is_type(home_score, json_type_null);

        int has_away = json_object_object_get_ex(
            goals, "away", &away_score
        ) && away_score != NULL &&
            !json_object_is_type(away_score, json_type_null);

        match->has_score = has_home && has_away;
    }

    return 0;
}
