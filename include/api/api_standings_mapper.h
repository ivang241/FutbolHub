
#ifndef FUTBOLHUB_API_STANDINGS_MAPPER_H
#define FUTBOLHUB_API_STANDINGS_MAPPER_H

#include <stddef.h>
#include <json-c/json.h>

#define API_STANDINGS_MAX_TEAMS 40
#define API_STANDINGS_MAX_GROUPS 8

typedef struct {
    int external_team_id;

    char team_name[100];
    char logo_url[512];

    int position;

    int played;
    int won;
    int drawn;
    int lost;

    int goals_for;
    int goals_against;
    int goal_difference;

    int points;
} ApiStanding;

typedef struct {
    int external_league_id;
    int season_year;

    size_t standing_count;
    ApiStanding standings[API_STANDINGS_MAX_TEAMS];
} ApiStandings;

int api_standings_mapper_read(
    struct json_object *item,
    ApiStandings *result
);

#endif
