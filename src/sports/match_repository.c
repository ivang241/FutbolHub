
#include "sports/match_repository.h"
#include <string.h>
#include <ctype.h>
#include <stddef.h>

static const Match matches[] = {

    {
        .id = 1,
        .competition = "LIGA MX",
        .home_team = "América",
        .away_team = "Chivas",
        .home_score = 0,
        .away_score = 0,
        .start_time = "20:00",
        .status = MATCH_SCHEDULED
    },

    {
        .id = 2,
        .competition = "PREMIER LEAGUE",
        .home_team = "Manchester City",
        .away_team = "Liverpool",
        .home_score = 1,
        .away_score = 1,
        .start_time = "15:30",
        .status = MATCH_LIVE
    },

    {
        .id = 3,
        .competition = "CHAMPIONS LEAGUE",
        .home_team = "Real Madrid",
        .away_team = "Bayern München",
        .home_score = 0,
        .away_score = 0,
        .start_time = "14:00",
        .status = MATCH_SCHEDULED
    },

    {
        .id = 4,
        .competition = "LA LIGA",
        .home_team = "Barcelona",
        .away_team = "Atlético de Madrid",
        .home_score = 2,
        .away_score = 1,
        .start_time = "18:00",
        .status = MATCH_FINISHED
    }

};

#define MATCH_COUNT (sizeof(matches) / sizeof(matches[0]))

const Match *match_repository_get_all(size_t *count)
{
    if (count != NULL) {
        *count = MATCH_COUNT;
    }

    return matches;
}

const Match *match_repository_get_by_id(int id)
{
    for (size_t i = 0; i < MATCH_COUNT; i++) {

        if (matches[i].id == id) {
            return &matches[i];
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
    size_t found = 0;

    if (results == NULL || capacity == 0) {
        return 0;
    }

    for (size_t i = 0; i < MATCH_COUNT; i++) {

        if (matches[i].status == status) {

            if (found < capacity) {
                results[found] = &matches[i];
            }

            found++;
        }
    }

    return found < capacity ? found : capacity;
}


static bool contains_ignore_case(
    const char *text,
    const char *query
)
{
    if (text == NULL || query == NULL) {
        return false;
    }

    size_t text_length = strlen(text);
    size_t query_length = strlen(query);

    if (query_length == 0) {
        return true;
    }

    if (query_length > text_length) {
        return false;
    }

    for (size_t i = 0; i <= text_length - query_length; i++) {

        size_t j = 0;

        while (j < query_length &&
               tolower((unsigned char)text[i + j]) ==
               tolower((unsigned char)query[j])) {
            j++;
        }

        if (j == query_length) {
            return true;
        }
    }

    return false;
}

size_t match_repository_search(
    const char *query,
    const Match **results,
    size_t capacity
)
{
    size_t found = 0;

    if (query == NULL || results == NULL || capacity == 0) {
        return 0;
    }

    for (size_t i = 0; i < MATCH_COUNT; i++) {

        bool is_match =
            contains_ignore_case(matches[i].home_team, query) ||
            contains_ignore_case(matches[i].away_team, query) ||
            contains_ignore_case(matches[i].competition, query);

        if (is_match) {

            if (found < capacity) {
                results[found] = &matches[i];
            }

            found++;
        }
    }

    return found < capacity ? found : capacity;
}

