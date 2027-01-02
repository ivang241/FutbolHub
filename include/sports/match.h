
#ifndef FUTBOLHUB_MATCH_H
#define FUTBOLHUB_MATCH_H

typedef enum {
    MATCH_SCHEDULED = 0,
    MATCH_LIVE = 1,
    MATCH_FINISHED = 2,
    MATCH_POSTPONED = 3,
    MATCH_CANCELLED = 4,
    MATCH_HALFTIME = 5
} MatchStatus;

typedef struct {
    int id;

    int competition_id;
    int season_id;
    int matchday_id;

    int home_team_id;
    int away_team_id;

    char competition[100];

    char match_date[11];
    char start_time[32];

    char home_team[100];
    char away_team[100];

    int home_score;
    int away_score;

    MatchStatus status;

    char venue[150];
    char provider[64];

    char external_id[64];

} Match;

const char *match_status_to_string(MatchStatus status);

#endif
