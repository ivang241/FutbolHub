
#ifndef FUTBOLHUB_COMPETITION_H
#define FUTBOLHUB_COMPETITION_H

typedef enum {
    COMPETITION_LEAGUE,
    COMPETITION_NATIONAL_CUP,
    COMPETITION_LEAGUE_CUP,
    COMPETITION_SUPER_CUP,
    COMPETITION_INTERNATIONAL
} CompetitionType;

typedef enum {
    COMPETITION_ACTIVE,
    COMPETITION_INACTIVE,
    COMPETITION_HISTORICAL
} CompetitionStatus;

typedef struct {
    int id;

    char country_code[4];

    char confederation[16];

    char name[100];

    CompetitionType type;

    int division;

    CompetitionStatus status;

    char season[16];

} Competition;

const char *competition_type_to_string(
    CompetitionType type
);

const char *competition_status_to_string(
    CompetitionStatus status
);

#endif
