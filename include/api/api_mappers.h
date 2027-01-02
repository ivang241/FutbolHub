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

int api_mapper_read_league(
    struct json_object *item,
    ApiLeague *league
);

int api_mapper_read_team(
    struct json_object *item,
    ApiTeam *team
);

#endif