#ifndef FUTBOLHUB_TEAM_H
#define FUTBOLHUB_TEAM_H

typedef struct {
    int id;

    char country_code[4];

    char name[100];
    char short_name[60];
    char code[10];

    char logo_url[512];

    int founded;

} Team;

#endif