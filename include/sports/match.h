
#ifndef FUTBOLHUB_MATCH_H
#define FUTBOLHUB_MATCH_H

#include <stdbool.h>

typedef enum {
    MATCH_SCHEDULED,
    MATCH_LIVE,
    MATCH_FINISHED,
    MATCH_POSTPONED
} MatchStatus;


typedef struct {
    int id;

    char competition[100];

    char match_date[11];

    char home_team[100];
    char away_team[100];

    int home_score;
    int away_score;

    char start_time[32];

    MatchStatus status;

} Match;


const char *match_status_to_string(MatchStatus status);



#endif
