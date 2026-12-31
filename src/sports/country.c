
#include "sports/country.h"

const char *country_region_to_string(CountryRegion region)
{
    switch (region) {

        case REGION_NORTH_AMERICA:
            return "Norteamérica";

        case REGION_SOUTH_AMERICA:
            return "Sudamérica";

        case REGION_EUROPE:
            return "Europa";

        case REGION_ASIA:
            return "Asia";

        case REGION_AFRICA:
            return "África";

        case REGION_OCEANIA:
            return "Oceanía";

        default:
            return "Desconocida";
    }
}
