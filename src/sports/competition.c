
#include "sports/competition.h"

const char *competition_type_to_string(
    CompetitionType type
)
{
    switch (type) {

        case COMPETITION_LEAGUE:
            return "Liga";

        case COMPETITION_NATIONAL_CUP:
            return "Copa nacional";

        case COMPETITION_LEAGUE_CUP:
            return "Copa de liga";

        case COMPETITION_SUPER_CUP:
            return "Supercopa";

        case COMPETITION_INTERNATIONAL:
            return "Internacional";

        default:
            return "Desconocido";
    }
}

const char *competition_status_to_string(
    CompetitionStatus status
)
{
    switch (status) {

        case COMPETITION_ACTIVE:
            return "Activa";

        case COMPETITION_INACTIVE:
            return "Inactiva";

        case COMPETITION_HISTORICAL:
            return "Histórica";

        default:
            return "Desconocida";
    }
}
