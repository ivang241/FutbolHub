
#ifndef FUTBOLHUB_STANDING_H
#define FUTBOLHUB_STANDING_H

typedef struct {
    int id;
    int season_id;
    int team_id;

    int position;

    int played;
    int won;
    int drawn;
    int lost;

    int goals_for;
    int goals_against;
    int goal_difference;

    int points;
} Standing;

#endif
