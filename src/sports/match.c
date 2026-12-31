
#include "sports/match.h"

const char *match_status_to_string(MatchStatus status)
{
    switch (status) {

        case MATCH_SCHEDULED:
            return "PRÓXIMAMENTE";

        case MATCH_LIVE:
            return "EN DIRECTO";

        case MATCH_FINISHED:
            return "FINALIZADO";

        case MATCH_POSTPONED:
            return "APLAZADO";

        default:
            return "DESCONOCIDO";
    }
}
