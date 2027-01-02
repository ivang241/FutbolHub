#ifndef FUTBOLHUB_PLAYER_H
#define FUTBOLHUB_PLAYER_H

typedef struct {
    int id;

    char name[120];
    char first_name[80];
    char last_name[80];

    char date_of_birth[16];
    char nationality_code[4];

    char position[40];
    char photo_url[512];

} Player;

#endif