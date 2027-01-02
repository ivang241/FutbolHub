#ifndef FUTBOLHUB_API_MAPPERS_H
#define FUTBOLHUB_API_MAPPERS_H

#include <stddef.h>
#include <json-c/json.h>

#define API_MAPPER_MAX_SEASONS 32

typedef struct {
    int year;
    int is_current;
} ApiSeason;

typedef struct {
    int external_id;

    char name[100];
    char type[32];

    char country_name[80];
    char country_code[4];

    ApiSeason seasons[API_MAPPER_MAX_SEASONS];
    size_t season_count;

    int current_season;
} ApiLeague;

typedef struct {
    int external_id;

    char name[100];
    char code[10];
    char country_name[80];
    char logo_url[512];

    int founded;
} ApiTeam;

typedef struct {
    int external_id;

    char name[120];
    char first_name[80];
    char last_name[80];

    char date_of_birth[16];
    char nationality[80];

    char position[40];
    char photo_url[512];

} ApiPlayer;

int api_mapper_read_league(
    struct json_object *item,
    ApiLeague *league
);

int api_mapper_read_team(
    struct json_object *item,
    ApiTeam *team
);

int api_mapper_read_player(
    struct json_object *item,
    ApiPlayer *player
);

typedef struct {
    int external_id;

    int competition_external_id;
    int season_year;

    int home_team_external_id;
    int away_team_external_id;

    char match_date[11];
    char start_time[32];

    char status[16];

    int home_score;
    int away_score;

    int has_score;

    char venue[150];
} ApiMatch;

int api_mapper_read_match(
    struct json_object *item,
    ApiMatch *match
);

#endif
